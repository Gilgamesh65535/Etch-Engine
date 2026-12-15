#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Asset.hpp"
#include "Globals.hpp"
#include "platform/IPlatform.hpp"
#include "render/Collision.hpp"
#include "render/TargetProperties.hpp"
#include "util/Cast.hpp"
#include "Variable.hpp"

class RenderedTarget;
extern bool g_redrawRequested;

enum class VideoState : uint8_t {
    OFF,
    ON,
    ON_FLIPPED
};

// Sprite:
// A Sprite is the definition of a character: its assets and the list of live
// clones, it does NOT hold running state

class Sprite {
public:
    std::string name;  // In Scratch, it's saved as a UTF-16 string, but in project.json it's always UTF-8
    std::vector<CostumeAsset> costumes;
    std::vector<SoundAsset> sounds;

    // All live instances (original + clones) of this sprite
    // The first element [0] is always the original RenderedTarget
    std::vector<std::unique_ptr<RenderedTarget>> clones;

    RenderedTarget* createClone();
};

// Target:
// A Target is a live instance with its own variable state
// Blocks are absent, Clawmark does not interpret the block tree directly

class Target {
public:
    uint32_t id;

    std::unordered_map<std::string, Variable> variables;

    Variable* lookupVariableById(const std::string& id);
    const Variable* lookupVariableById(const std::string& id) const;

    Variable* lookupVariableByNameAndType(const std::string& name, std::string type, bool skipStage = false);
    const Variable* lookupVariableByNameAndType(const std::string& name, std::string type, bool skipStage = false) const;

    void dispose() {
        variables.clear();
    }
};

// RenderedTarget:
// Extends Target with all visual/audible state for a specific instance of a
// Sprite on stage. The stage itself is also a RenderedTarget (isStage = true)

class RenderedTarget : public Target {
public:
    Sprite* sprite = nullptr;  // Non-owning pointer back to parent Sprite

    Effects effects;
    uint32_t drawableId = 0;  // Render-engine texture ID for current costume

    bool isOriginal = true;  // False for clones
    bool isStage = false;

    // Some of this stuff differs from SDL, the rendering code automatically converts it to SDL's coordinate system and rotation system
    double x = 0.0;  // 0 is center of stage, +x is right, -x is left, unlike SDL where 0 is left edge of window
    double y = 0.0;  // 0 is center of stage, +y is up, -y is down, unlike SDL where 0 is top edge of window and +y is down
    double direction = 90.0;  // 90° is facing right, unlike SDL where 0° is facing right
    bool draggable = false;
    bool dragging = false;
    bool visible = true;
    double size = 100.0;  // Percentage

    uint32_t currentCostume = 0;
    RotationStyle rotationStyle = RotationStyle::ALL_AROUND;

    double volume = 100.0;
    double tempo = 60.0;

    // Extension fields, may be permanently stubbed
    double videoTransparency = 50.0;
    VideoState videoState = VideoState::ON;
    std::string textToSpeechLanguage;

    // Rendered target functions for blocks

    void setXY(double x, double y, bool force = false);

    inline void setDirection(double direction) {
        if (isStage || !std::isfinite(direction)) return;
        if (visible) g_redrawRequested = true;

        // Keep direction between -179 and +180 degrees
        direction = std::fmod(direction, 360.0);
        while (direction > 180.0) direction -= 360.0;
        while (direction <= -180.0) direction += 360.0;
        this->direction = direction;
    }

    inline void setDraggable(bool draggable) {
        if (isStage) return;
        this->draggable = !!draggable;
    }

    inline void setVisible(bool visible) {
        if (isStage) return;
        this->visible = !!visible;
        if (this->visible) g_redrawRequested = true;
    }

    inline void setSize(double size) {
        if (isStage || !std::isfinite(size)) return;
        if (!sprite || sprite->costumes.empty()) return;

        const CostumeAsset& costume = sprite->costumes[currentCostume];

        if (costume.width <= 0 || costume.height <= 0 ||
            costume.bitmapResolution <= 0) {
            return;
        }

        const double origW = static_cast<double>(costume.width) / costume.bitmapResolution;
        const double origH = static_cast<double>(costume.height) / costume.bitmapResolution;

        if (!std::isfinite(origW) || !std::isfinite(origH) || origW <= 0.0 || origH <= 0.0) {
            return;
        }

        const double minScale = std::min(1.0, std::max(5.0 / origW, 5.0 / origH));
        const double maxScale = std::min(
            (1.5 * g_config.stageWidth) / origW,
            (1.5 * g_config.stageHeight) / origH
        );

        this->size = std::clamp(size / 100.0, minScale, maxScale) * 100.0;
        if (visible) g_redrawRequested = true;
    }

    inline void setEffect(const std::string& effectName, double value) {
        if (effectName == "color") {
            effects.color = static_cast<float>(value);
        } else if (effectName == "fisheye") {
            effects.fisheye = static_cast<float>(value);
        } else if (effectName == "whirl") {
            effects.whirl = static_cast<float>(value);
        } else if (effectName == "pixelate") {
            effects.pixelate = static_cast<float>(value);
        } else if (effectName == "mosaic") {
            effects.mosaic = static_cast<float>(value);
        } else if (effectName == "brightness") {
            effects.brightness = static_cast<float>(value);
        } else if (effectName == "ghost") {
            effects.ghost = static_cast<float>(value);
        }
        if (visible) g_redrawRequested = true;
    }

    inline void clearEffects() {
        if (visible) g_redrawRequested = true;
        this->effects = Effects();
    }

    inline bool isTouchingObject(const std::string& requestedObject) {
        if (requestedObject == "_mouse_") {
            // TODO: If no mouse, return false
            const double mouseX = g_platform->getMouseX();
            const double mouseY = g_platform->getMouseY();
            return this->isTouchingPoint(mouseX, mouseY);
        } else if (requestedObject == "_edge_") {
            return this->isTouchingEdge();
        }
        return this->isTouchingSprite(requestedObject);
    }

    bool isTouchingPoint(const double x, const double y);

    inline bool isTouchingEdge() {
        return false;  // Stub
    }

    bool isTouchingSprite(const std::string& spriteName);

    inline void setCostume(double index) {
        if (visible) g_redrawRequested = true;

        if (!sprite || sprite->costumes.empty()) return;

        if (!std::isfinite(index)) {
            currentCostume = 0;
            return;
        }

        const int numCostumes = static_cast<int>(sprite->costumes.size());
        const int roundedIndex = static_cast<int>(std::round(index));
        const int indexInt = ((roundedIndex % numCostumes) + numCostumes) % numCostumes;

        currentCostume = static_cast<uint32_t>(indexInt);
    }

    double getLayerOrder() const;

    void goToFront();

    void goToBack();

    void goForwardLayers(double layers);

    void goBackwardLayers(double layers);

    void goBehindOther(const RenderedTarget* other);

    RenderedTarget* makeClone();

private:
    // std::pair<double, double> getFencedPosition(double newX, double newY);
};