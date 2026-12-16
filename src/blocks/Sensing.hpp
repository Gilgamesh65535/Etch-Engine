#pragma once

#include <cmath>
#include <ctime>

#include "util/Cast.hpp"
#include "Globals.hpp"
#include "platform/IPlatform.hpp"
#include "Runtime.hpp"
#include "Sprite.hpp"

namespace {
    inline bool isTouchingPoint(const double x, const double y) {
        return false;  // Stub
    }
}

namespace Sensing {
    inline void askAndWait(RenderedTarget& target, const std::any& question) {
        // Stub
    }

    inline std::string getAnswer(const RenderedTarget& target) {  // Might not even need RenderedTarget?
        return "";  // Stub
    }

    inline bool touchingObject(RenderedTarget& target, const std::any& objectMenu) {
        std::string objectMenuStr = Cast::toString(objectMenu);
        return target.isTouchingObject(objectMenuStr);
    }

    inline bool touchingColor(const RenderedTarget& target, const std::any& color) {
        return false;  // Stub
    }

    inline bool colorTouchingColor(const RenderedTarget& target, const std::any& color1, const std::any& color2) {  // This is like the Hitler of Scratch blocks
        return false;  // Stub
    }

    inline double distanceTo(const RenderedTarget& target, const std::any& distanceToMenu) {
        if (target.isStage) return 10000.0;

        double targetX = 0.0;
        double targetY = 0.0;

        if (Cast::toString(distanceToMenu) == "_mouse_") {
            if (g_platform) {
                targetX = g_platform->getMouseX();
                targetY = g_platform->getMouseY();
            }
        } 

        const double dx = target.x - targetX;
        const double dy = target.y - targetY;
        return std::sqrt(dx * dx + dy * dy);
    }

    inline void setDragMode(RenderedTarget& target, const std::any& dragMode) {
        target.setDraggable(Cast::toString(dragMode) == "draggable");
    }

    inline double getTimer() {
        return g_timer;
    }

    inline void resetTimer() {
        g_timer = 0.0;
    }

    inline double getMouseX() {
        return g_platform ? g_platform->getMouseX() : 0.0;
    }

    inline double getMouseY() {
        return g_platform ? g_platform->getMouseY() : 0.0;
    }

    inline bool getMouseDown() {
        return g_platform ? g_platform->getMouseDown() : false;
    }

    inline double current(const std::string& currentMenu) {
        const std::chrono::system_clock::time_point now = g_platform->getCurrentDateTime();
        const std::time_t time = std::chrono::system_clock::to_time_t(now);
        const std::tm* date = std::localtime(&time);

        if (!date) return 0.0;

        if (currentMenu == "year") {
            return static_cast<double>(date->tm_year + 1900);
        } else if (currentMenu == "month") {
            return static_cast<double>(date->tm_mon + 1);
        } else if (currentMenu == "date") {
            return static_cast<double>(date->tm_mday);
        } else if (currentMenu == "day of week") {
            return static_cast<double>(date->tm_wday + 1);
        } else if (currentMenu == "hour") {
            return static_cast<double>(date->tm_hour);
        } else if (currentMenu == "minute") {
            return static_cast<double>(date->tm_min);
        } else if (currentMenu == "second") {
            return static_cast<double>(date->tm_sec);
        }

        return 0.0;
    }

    inline bool getKeyPressed(const std::any& key) {
        return g_platform ? g_platform->getKeyPressed(Cast::toString(key)) : false;
    }

    inline double daysSince2000() {  // WE <3 THE DAYS SINCE 2000 BLOCK!!!
        using namespace std::chrono;
        const auto sinceEpoch = g_platform->getCurrentDateTime().time_since_epoch();
        const double secs = duration<double>(sinceEpoch).count();   // keeps the fraction
        return (secs - 946684800.0) / 86400.0;
    }

    inline double getLoudness() {
        return 0.0;  // Stub
    }

    inline bool isLoud() {
        return getLoudness() > 10.0;
    }

    inline std::any getAttributeOf(const std::string& property, const std::any& object) {
        const RenderedTarget* attrTarget = nullptr;

        if (object.type() == typeid(std::string) &&
            Cast::toString(object) == "_stage_") {
            attrTarget = g_scene->getTargetForStage();
        } else if (object.type() == typeid(std::string)) {
            const std::string targetName = Cast::toString(object);
            attrTarget = g_scene->getSpriteTargetByName(targetName);
        }

        if (!attrTarget) return 0.0;

        if (attrTarget->isStage) {
            if (property == "background #" || property == "backdrop #") {
                return static_cast<double>(attrTarget->currentCostume) + 1.0;
            } else if (property == "backdrop name") {
                return attrTarget->sprite->costumes[attrTarget->currentCostume].name;
            } else if (property == "volume") {
                return attrTarget->volume;
            }
        } else {
            if (property == "x position") {
                return attrTarget->x;
            } else if (property == "y position") {
                return attrTarget->y;
            } else if (property == "direction") {
                return attrTarget->direction;
            } else if (property == "costume #") {
                return static_cast<double>(attrTarget->currentCostume) + 1.0;
            } else if (property == "costume name") {
                return attrTarget->sprite->costumes[attrTarget->currentCostume].name;
            } else if (property == "size") {
                return attrTarget->size;
            } else if (property == "volume") {
                return attrTarget->volume;
            }
        }

        const Variable* variable = attrTarget->lookupVariableByNameAndType(property, "", true);
        if (variable) {
            if (const auto* scalar = std::get_if<std::any>(&variable->value)) return *scalar;
        }

        return 0;
    }

    inline std::string getUsername() {
        return "Stub";  // Stub
    }
}