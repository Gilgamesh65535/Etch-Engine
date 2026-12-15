#include "Sprite.hpp"

#include <cmath>
#include <limits>
#include "Globals.hpp"
#include "render/Collision.hpp"
#include "Runtime.hpp"

// Sprite class functions

RenderedTarget* Sprite::createClone() {
    auto newClone = std::make_unique<RenderedTarget>();
    newClone->sprite = this;
    newClone->isOriginal = clones.empty();
    RenderedTarget* raw = newClone.get();  // grab the pointer before ownership moves
    clones.push_back(std::move(newClone));
    return raw;
}

// RenderedTarget class functions

void RenderedTarget::setXY(double x, double y, bool force) {
    if (isStage) return;
    if (dragging && !force) return;
    //auto [fx, fy] = getFencedPosition(x, y);
    auto fx = x;
    auto fy = y;
    this->x = fx;
    this->y = fy;
    if (visible) g_redrawRequested = true;
}

/*
std::pair<double, double> RenderedTarget::getFencedPosition(const double x, const double y) {
    double newX = x;
    double newY = y;

    const CostumeAsset& costume = sprite->costumes[currentCostume];

    double scaledW = (costume.width * size / 100.0) / costume.bitmapResolution;
    double scaledH = (costume.height * size / 100.0) / costume.bitmapResolution;
    double rcX = (costume.rotationCenterX * size / 100.0) / costume.bitmapResolution;
    double rcY = (costume.rotationCenterY * size / 100.0) / costume.bitmapResolution;

    double aabbLeft, aabbRight, aabbTop, aabbBottom;

    if (rotationStyle == RotationStyle::ALL_AROUND) {
        double angleRad = (direction - 90.0) * M_PI / 180.0;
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

        aabbLeft   = newX + minX;
        aabbRight  = newX + maxX;
        aabbBottom = newY + minY;
        aabbTop    = newY + maxY;
    } else {
        aabbLeft   = newX - rcX;
        aabbRight  = newX + (scaledW - rcX);
        aabbBottom = newY - rcY;
        aabbTop    = newY + (scaledH - rcY);
    }

    double aabbW = aabbRight - aabbLeft;
    double aabbH = aabbTop - aabbBottom;

    double inset = std::floor(std::min(aabbW, aabbH) / 2.0);
    double sx = 240.0 - std::min(15.0, inset);
    double sy = 180.0 - std::min(15.0, inset);

    if (aabbRight < -sx) {
        newX = std::ceil(newX - (sx + aabbRight));
    } else if (aabbLeft > sx) {
        newX = std::floor(newX + (sx - aabbLeft));
    }

    if (aabbBottom < -sy) {
        newY = std::ceil(newY - (sy + aabbBottom));
    } else if (aabbTop > sy) {
        newY = std::floor(newY + (sy - aabbTop));
    }

    return {newX, newY};
}
*/

bool RenderedTarget::isTouchingPoint(const double x, const double y) {
    return Collision::cloneTouching(*this, x, y);
}

bool RenderedTarget::isTouchingSprite(const std::string& spriteName) {
    const std::string spriteNameStr = Cast::toString(spriteName);
    const RenderedTarget* firstClone = g_scene->getSpriteTargetByName(spriteNameStr);
    if (!firstClone || !firstClone->sprite) return false;

    std::vector<const RenderedTarget*> candidates;
    candidates.reserve(firstClone->sprite->clones.size());

    for (const auto& clone : firstClone->sprite->clones) {
        if (!clone || clone->dragging) continue;
        candidates.push_back(clone.get());
    }

    return Collision::isTouchingClones(*this, candidates);
}

double RenderedTarget::getLayerOrder() const {
    auto it = std::find_if(g_scene->sprites.begin(), g_scene->sprites.end(),
        [&](const std::unique_ptr<Sprite>& p) { return p.get() == this->sprite; });
    if (it == g_scene->sprites.end()) return -1.0;
    return static_cast<double>(std::distance(g_scene->sprites.begin(), it));
}

void RenderedTarget::goToFront() {
    g_scene->moveLayerOrder(*this, +std::numeric_limits<double>::infinity());
}

void RenderedTarget::goToBack() {
    g_scene->moveLayerOrder(*this, -std::numeric_limits<double>::infinity());
}

void RenderedTarget::goForwardLayers(double layers) {
    g_scene->moveLayerOrder(*this, layers);
}

void RenderedTarget::goBackwardLayers(double layers) {
    g_scene->moveLayerOrder(*this, -layers);
}

void RenderedTarget::goBehindOther(const RenderedTarget* other) {
    if (!other) return;
    if (this == other) return;

    const double otherLayer = other->getLayerOrder();
    g_scene->moveLayerOrder(*this, otherLayer - getLayerOrder());
}

RenderedTarget* RenderedTarget::makeClone() {
    if (!g_scene->clonesAvailable() || this->isStage) return nullptr;

    RenderedTarget* newClone = this->sprite->createClone();
    newClone->x = this->x;
    newClone->y = this->y;
    newClone->direction = this->direction;
    newClone->draggable = this->draggable;
    newClone->visible = this->visible;
    newClone->size = this->size;
    newClone->currentCostume = this->currentCostume;
    newClone->rotationStyle = this->rotationStyle;
    newClone->effects = this->effects;
    newClone->variables = this->variables;
    newClone->volume = this->volume;   // your earlier version copied these, and
    newClone->tempo = this->tempo;     // the new one dropped them
    return newClone;
}