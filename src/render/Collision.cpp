#include "render/Collision.hpp"

#include <algorithm>
#include <cmath>
#include "Sprite.hpp"

namespace {
    struct Rect { double left, right, bottom, top; };  // Stage space, +y is up (like Scratch)

    bool overlaps(const Rect& a, const Rect& b) {
        return a.left <= b.right && b.left <= a.right &&
               a.bottom <= b.top && b.bottom <= a.top;
    }
    Rect intersection(const Rect& a, const Rect& b) {
        return { std::max(a.left, b.left), std::min(a.right, b.right),
                 std::max(a.bottom, b.bottom), std::min(a.top, b.top) };
    }
    Rect unionOf(const Rect& a, const Rect& b) {
        return { std::min(a.left, b.left), std::max(a.right, b.right),
                 std::min(a.bottom, b.bottom), std::max(a.top, b.top) };
    }

    // The clone's bounding box on the stage
    Rect getBounds(const RenderedTarget& t) {
        const CostumeAsset& costume = t.sprite->costumes[t.currentCostume];

        double scaledW = (costume.width * t.size / 100.0) / costume.bitmapResolution;
        double scaledH = (costume.height * t.size / 100.0) / costume.bitmapResolution;
        double rcX = (costume.rotationCenterX * t.size / 100.0) / costume.bitmapResolution;
        double rcY = (costume.rotationCenterY * t.size / 100.0) / costume.bitmapResolution;

        if (t.rotationStyle == RotationStyle::ALL_AROUND) {
            double angleRad = (t.direction - 90.0) * M_PI / 180.0;
            double cosA = std::cos(angleRad);
            double sinA = std::sin(angleRad);

            double corners[4][2] = {
                { -rcX,          -rcY          },
                { scaledW - rcX, -rcY          },
                { scaledW - rcX, scaledH - rcY },
                { -rcX,          scaledH - rcY }
            };

            double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
            for (auto& corner : corners) {
                double rx = corner[0] * cosA - corner[1] * sinA;
                double ry = corner[0] * sinA + corner[1] * cosA;
                minX = std::min(minX, rx);
                maxX = std::max(maxX, rx);
                minY = std::min(minY, ry);
                maxY = std::max(maxY, ry);
            }

            return { t.x + minX, t.x + maxX, t.y - maxY, t.y + (-minY) };
        } else {
            return { t.x - rcX, t.x + (scaledW - rcX), t.y - (scaledH - rcY), t.y + rcY };
        }
    }

    // Is this clone solid at this stage point?
    bool isSolidAt(const RenderedTarget& t, double x, double y) {
        if (!t.sprite || t.currentCostume >= t.sprite->costumes.size()) return false;
        const CostumeAsset& costume = t.sprite->costumes[t.currentCostume];
        if (!costume.silhouette) return false;  // No mask yet, so treat as not solid

        // Same scale renderScene uses (stage pixels per costume pixel)
        const double scale = t.size / 100.0 / costume.bitmapResolution;

        // Step 1: offset from the sprite's position, with y flipped to point DOWN
        double dx = x - t.x;
        double dy = t.y - y;

        // Step 2: undo the rotation
        double angleRad = 0.0;
        if (t.rotationStyle == RotationStyle::ALL_AROUND) {
            angleRad = (t.direction - 90.0) * M_PI / 180.0;
        }
        const double cosA = std::cos(-angleRad);  // Negative angle = rotate backwards
        const double sinA = std::sin(-angleRad);
        double ux = dx * cosA - dy * sinA;
        double uy = dx * sinA + dy * cosA;

        // Mirrored sprites (the renderer flips these), so flip the x offset too
        if (t.rotationStyle == RotationStyle::LEFT_RIGHT && t.direction < 0.0) {
            ux = -ux;
        }

        // Steps 3 + 4: back to costume pixels, measured from the rotation center
        const double u = costume.rotationCenterX + ux / scale;
        const double v = costume.rotationCenterY + uy / scale;

        // solid() already returns false for out-of-range pixels
        return costume.silhouette->solid(static_cast<int>(std::floor(u)),
                                        static_cast<int>(std::floor(v)));
    }

    // Stage geometry, from RenderWebGL.js
    constexpr double MAX_TOUCH_W = 3.0, MAX_TOUCH_H = 3.0; // MAX_TOUCH_SIZE

    // clientSpaceToScratchBounds
    Rect clientSpaceToScratchBounds(double centerX, double centerY, double width, double height) {
        const double clientToScratchX = g_config.stageWidth / g_config.stageWidth;
        const double clientToScratchY = g_config.stageHeight / g_config.stageHeight;

        width  *= clientToScratchX;
        height *= clientToScratchY;

        width  = std::max(1.0, std::min(std::round(width),  MAX_TOUCH_W));
        height = std::max(1.0, std::min(std::round(height), MAX_TOUCH_H));

        const double x = (centerX * clientToScratchX) - ((width - 1.0) / 2.0);
        // + because scratch y is inverted
        const double y = (centerY * clientToScratchY) + ((height - 1.0) / 2.0);

        const double xOfs = (static_cast<int>(width)  % 2) ? 0.0 : -0.5;
        const double yOfs = (static_cast<int>(height) % 2) ? 0.0 : -0.5;

        return {
            std::floor((g_config.stageWidth / -2) / 2.0 + x + xOfs),  // Left
            std::floor((g_config.stageWidth / -2) / 2.0 + x + xOfs + width - 1.0),  // Right
            std::ceil((g_config.stageHeight / 2) / 2.0 - y + yOfs),  // Bottom
            std::ceil((g_config.stageHeight / 2) / 2.0 - y + yOfs + height - 1.0)  // Top
        };
    }
}

namespace Collision {
    bool cloneTouching(const RenderedTarget& self, double centerX, double centerY,
                    double touchWidth, double touchHeight) {
        const Rect bounds = clientSpaceToScratchBounds(centerX, centerY, touchWidth, touchHeight);

        // Same loop order as Scratch: rows (y) outside, columns (x) inside
        for (int y = static_cast<int>(bounds.bottom); y <= static_cast<int>(bounds.top); y++) {
            for (int x = static_cast<int>(bounds.left); x <= static_cast<int>(bounds.right); x++) {
                if (isSolidAt(self, x, y)) return true;
            }
        }
        return false;
    }

    static bool isTouchingClonesImpl(const RenderedTarget& self, const std::vector<const RenderedTarget*>& candidates) {
        if (!self.visible) return false;  // Invisible sprites touch nothing

        const Rect selfBounds = getBounds(self);

        // Phase 1: cheap rejection
        // Keep only candidates whose box overlaps self's box, and grow `overlap` to cover all of those overlap regions
        std::vector<const RenderedTarget*> nearby;
        Rect overlap{};
        bool haveOverlap = false;

        for (const RenderedTarget* c : candidates) {
            if (c == &self || !c->visible) continue;  // Skip myself and invisible ones
            const Rect cb = getBounds(*c);
            if (!overlaps(selfBounds, cb)) continue;

            const Rect inter = intersection(selfBounds, cb);
            overlap = haveOverlap ? unionOf(overlap, inter) : inter;
            haveOverlap = true;
            nearby.push_back(c);
        }
        if (!haveOverlap) return false;

        // Phase 2: brute-force pixel check (Scratch snaps bounds outward to whole pixels)
        const int x0 = static_cast<int>(std::floor(overlap.left));
        const int x1 = static_cast<int>(std::ceil(overlap.right));
        const int y0 = static_cast<int>(std::floor(overlap.bottom));
        const int y1 = static_cast<int>(std::ceil(overlap.top));

        for (int x = x0; x <= x1; x++) {
            for (int y = y0; y <= y1; y++) {
                if (!isSolidAt(self, x, y)) continue;  // Cheaper to test mine first
                for (const RenderedTarget* c : nearby) {
                    if (isSolidAt(*c, x, y)) return true;  // Both solid here, so they are touching
                }
            }
        }
        return false;
    }

    bool isTouchingClones(const RenderedTarget& self, const std::vector<const RenderedTarget*>& candidates) {
        // TODO: Remove this debug code once the collision detection is working correctly
        static bool last = false;
        const bool result = isTouchingClonesImpl(self, candidates);

        const bool isPlayerHitbox = self.sprite->name == "Player" &&
            self.sprite->costumes[self.currentCostume].name == "player hitbox";

        if (isPlayerHitbox && result != last) {
            std::cout << "player hitbox touching -> " << (result ? "TRUE" : "false")
                    << " at (" << self.x << ", " << self.y << ")" << std::endl;
            last = result;
        }
        return result;
    }
}