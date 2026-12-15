#pragma once

#include <random>
#include "Globals.hpp"
#include "Runtime.hpp"
#include "Sequencer.hpp"
#include "Sprite.hpp"
#include "Variable.hpp"
#include "util/Cast.hpp"

namespace {
    inline void _renderBubble(RenderedTarget& target) {
        // Stub
    }

    inline void _setCostume(RenderedTarget& target, const std::any& requestedCostume, bool optZeroIndex = false) {
        if (requestedCostume.type() == typeid(double)) {
            // Numbers are always treated as costume indices
            target.setCostume(std::any_cast<double>(requestedCostume) - (optZeroIndex ? 0.0 : 1.0));  // Convert 1-based to 0-based
        } else if (requestedCostume.type() == typeid(std::string)) {
            const std::string& s = std::any_cast<const std::string&>(requestedCostume);
            // Try by name first
            int costumeNameIndex = -1;
            for (size_t i = 0; i < target.sprite->costumes.size(); ++i) {
                if (target.sprite->costumes[i].name == s) {
                    costumeNameIndex = static_cast<int>(i);
                    break;
                }
            }
            if (costumeNameIndex != -1) {
                target.setCostume(static_cast<double>(costumeNameIndex));
                return;
            }
            // This has got to be the weirdest part of Scratch's code.
            // Literally create a new project and set a variable to "next costume" and have a sprite change it's costume to that variable.
            // It will increment the costume. I'm not even kidding. Literally go do this now.
            if (s == "next costume") {
                target.setCostume(static_cast<double>(target.currentCostume) + 1.0);
            } else if (s == "previous costume") {
                target.setCostume(static_cast<double>(target.currentCostume) - 1.0);
            } else if (!Cast::isWhiteSpace(s) && !std::isnan(Cast::toNumber(requestedCostume))) {
                // Try to parse as a number
                target.setCostume(Cast::toNumber(requestedCostume) - 1.0);  // Convert 1-based to 0-based
            }
        }
    }

    inline void _setBackdrop(RenderedTarget& target, const std::any& requestedCostume, bool optZeroIndex = false) {
        if (requestedCostume.type() == typeid(double)) {
            // Numbers are always treated as costume indices
            target.setCostume(std::any_cast<double>(requestedCostume) - (optZeroIndex ? 0.0 : 1.0));  // Convert 1-based to 0-based
        } else if (requestedCostume.type() == typeid(std::string)) {
            const std::string& s = std::any_cast<const std::string&>(requestedCostume);
            // Try by name first
            int costumeNameIndex = -1;
            for (size_t i = 0; i < target.sprite->costumes.size(); ++i) {
                if (target.sprite->costumes[i].name == s) {
                    costumeNameIndex = static_cast<int>(i);
                    break;
                }
            }
            if (costumeNameIndex != -1) {
                target.setCostume(static_cast<double>(costumeNameIndex));
                return;
            }
            // Just like my rant in the function above, the same thing applies here.
            // Scratch is so weird.
            if (s == "next backdrop") {
                target.setCostume(static_cast<double>(target.currentCostume) + 1.0);
            } else if (s == "previous backdrop") {
                target.setCostume(static_cast<double>(target.currentCostume) - 1.0);
            } else if (s == "random backdrop") {
                const int numCostumes = static_cast<int>(target.sprite->costumes.size());
                if (numCostumes > 1) {
                    const int costumeToExclude = static_cast<int>(target.currentCostume);
                    // JS has a function for getting a random number with an excluded value, but C++ doesn't so we have our own implementation here
                    static std::mt19937 rng(std::random_device{}());
                    std::uniform_int_distribution<int> dist(0, numCostumes - 2);
                    int randomIndex = dist(rng);
                    if (randomIndex >= costumeToExclude) randomIndex++;
                    target.setCostume(static_cast<double>(randomIndex));
                }
            } else if (!Cast::isWhiteSpace(s) && !std::isnan(Cast::toNumber(requestedCostume))) {
                // Try to parse as a number
                target.setCostume(Cast::toNumber(requestedCostume) - 1.0);  // Convert 1-based to 0-based
            } else {
                return;  // Nothing matched, do nothing
            }
            const std::string& newName = target.sprite->costumes[target.currentCostume].name;
            Sequencer::startHats(HatType::WHEN_BACKDROP_SWITCHES_TO, {{"BACKDROP", newName}});
        }
    }

    inline double clampEffect(const std::string& effect, double value) {
        double clampedValue = value;
        if (effect == "ghost") {
            clampedValue = std::clamp(value, 0.0, 100.0);
        } else if (effect == "brightness") {
            clampedValue = std::clamp(value, -100.0, 100.0);
        }
        return clampedValue;
    }
}

namespace Looks {
    inline void say(RenderedTarget& target, const std::any& message) {
        // Stub
    }

    inline void sayForSecs(RenderedTarget& target, const std::any& message, const std::any& seconds) {
        // Stub
    }

    inline void think(RenderedTarget& target, const std::any& message) {
        // Stub
    }

    inline void thinkForSecs(RenderedTarget& target, const std::any& message, const std::any& seconds) {
        // Stub
    }

    inline void show(RenderedTarget& target) {
        target.setVisible(true);
        _renderBubble(target);
    }

    inline void hide(RenderedTarget& target) {
        target.setVisible(false);
        _renderBubble(target);
    }

    inline void switchCostume(RenderedTarget& target, const std::any& costumeValue) {
        _setCostume(target, costumeValue, false);
    }

    inline void nextCostume(RenderedTarget& target) {
        _setCostume(target, target.currentCostume + 1.0, true);
    }

    inline void switchBackdrop(const std::any& costumeValue) {
        RenderedTarget* stage = g_scene->getTargetForStage();
        if (stage) _setBackdrop(*stage, costumeValue, false);
    }

    inline void switchBackdropAndWait(const std::any& costumeValue) {
        // Stub
    }

    inline void nextBackdrop() {
        RenderedTarget* stage = g_scene->getTargetForStage();
        if (stage) _setBackdrop(*stage, stage->currentCostume + 1.0, true);
    }

    inline void changeEffect(RenderedTarget& target, const std::any& effect, const std::any& change) {
        const std::string effectName = JS::toLowerCase(Cast::toString(effect));
        const double changeValue = Cast::toNumber(change);

        double currentValue = 0.0;
        if (effectName == "color") {
            currentValue = target.effects.color;
        } else if (effectName == "fisheye") {
            currentValue = target.effects.fisheye;
        } else if (effectName == "whirl") {
            currentValue = target.effects.whirl;
        } else if (effectName == "pixelate") {
            currentValue = target.effects.pixelate;
        } else if (effectName == "mosaic") {
            currentValue = target.effects.mosaic;
        } else if (effectName == "brightness") {
            currentValue = target.effects.brightness;
        } else if (effectName == "ghost") {
            currentValue = target.effects.ghost;
        }

        const double newValue = clampEffect(effectName, changeValue + currentValue);
        target.setEffect(effectName, newValue);
    }

    inline void setEffect(RenderedTarget& target, const std::any& effect, const std::any& value) {
        const std::string effectName = JS::toLowerCase(Cast::toString(effect));
        const double valueNumber = Cast::toNumber(value);
        const double clampedValue = clampEffect(effectName, valueNumber);
        target.setEffect(effectName, clampedValue);
    }

    inline void clearEffects(RenderedTarget& target) {
        target.clearEffects();
    }

    inline void changeSize(RenderedTarget& target, const std::any& change) {
        target.setSize(target.size + Cast::toNumber(change));
    }

    inline void setSize(RenderedTarget& target, const std::any& size) {
        target.setSize(Cast::toNumber(size));
    }

    inline void goToFrontBack(RenderedTarget& target, const std::string& frontBack) {
        if (target.isStage) return;
        if (frontBack == "front") {
            target.goToFront();
        } else if (frontBack == "back") {
            target.goToBack();
        }
    }

    inline void goForwardBackwardLayers(RenderedTarget& target, const std::string& forwardBackward, const std::any& num) {
        if (!target.isStage) {
            if (forwardBackward == "forward") {
                target.goForwardLayers(Cast::toNumber(num));
            } else if (forwardBackward == "backward") {
                target.goBackwardLayers(Cast::toNumber(num));
            }
        }
    }

    inline double getSize(const RenderedTarget& target) {
        return std::round(target.size);
    }

    inline std::any getBackdropNumberName(const std::string& numberName) {
        RenderedTarget* stage = g_scene->getTargetForStage();
        if (numberName == "number") {
            return static_cast<double>(stage->currentCostume) + 1.0;
        } else {  // Name
            return stage->sprite->costumes[stage->currentCostume].name;
        }
    }

    inline std::any getCostumeNumberName(const RenderedTarget& target, const std::string& numberName) {
        if (numberName == "number") {
            return static_cast<double>(target.currentCostume) + 1.0;
        } else {  // Name
            return target.sprite->costumes[target.currentCostume].name;
        }
    }
}