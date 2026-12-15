#pragma once

#include <array>
#include <cmath>
#include <optional>
#include "util/Cast.hpp"
#include "Globals.hpp"
#include "platform/IPlatform.hpp"
#include "Sprite.hpp"

namespace {
    inline double limitPrecision(double coordinate) {
        const double rounded = std::round(coordinate);
        const double delta = coordinate - rounded;
        return (std::abs(delta) < 1e-9) ? rounded : coordinate;
    }

    inline std::optional<std::array<double, 2>> getTargetXY(const std::string& targetName) {
        if (targetName == "_mouse_") {
            if (!g_platform) return std::nullopt;
            return std::array<double, 2>{ g_platform->getMouseX(), g_platform->getMouseY() };
        }
        if (targetName == "_random_") {
            const double x = static_cast<double>(rand()) / RAND_MAX * g_config.stageWidth - g_config.stageWidth / 2.0;
            const double y = static_cast<double>(rand()) / RAND_MAX * g_config.stageHeight - g_config.stageHeight / 2.0;
            return std::array<double, 2>{ std::round(x), std::round(y) };
        }
        const RenderedTarget* t = g_scene->getSpriteTargetByName(targetName);
        if (!t) return std::nullopt;  // 404
        return std::array<double, 2>{ t->x, t->y };
    }
}

namespace Motion {
    inline void moveSteps(RenderedTarget& target, const std::any& steps) {
        // Convert Scratch direction to radians
        const double angleRad = (target.direction - 90.0) * (M_PI / 180.0);
        const double stepCount = Cast::toNumber(steps);
        target.setXY(target.x + stepCount * std::cos(angleRad),
                    target.y + stepCount * std::sin(angleRad));
    }

    inline void goToXY(RenderedTarget& target, const std::any& x, const std::any& y) {
        target.setXY(Cast::toNumber(x), Cast::toNumber(y));
    }

    inline void goTo(RenderedTarget& target, const std::any& targetName) {
        const auto targetXY = getTargetXY(Cast::toString(targetName));
        if (targetXY) target.setXY((*targetXY)[0], (*targetXY)[1]);
    }

    inline void turnRight(RenderedTarget& target, const std::any& degrees) {
        target.setDirection(target.direction + Cast::toNumber(degrees));
    }

    inline void turnLeft(RenderedTarget& target, const std::any& degrees) {
        target.setDirection(target.direction - Cast::toNumber(degrees));
    }

    inline void pointInDirection(RenderedTarget& target, const std::any& direction) {
        target.setDirection(Cast::toNumber(direction));
    }

    inline void pointTowards(RenderedTarget& target, const std::any& towards) {
        double targetX = 0.0;
        double targetY = 0.0;

        const std::string towardsStr = Cast::toString(towards);
        if (towardsStr == "_mouse_") {
            targetX = g_platform->getMouseX();
            targetY = g_platform->getMouseY();
        } else if (towardsStr == "_random_") {
            const double randomDirection = std::round(static_cast<double>(rand()) / RAND_MAX * 360.0) - 180.0;
            target.setDirection(randomDirection);
            return;
        } else {
            const RenderedTarget* pointTarget = g_scene->getSpriteTargetByName(towardsStr);
            if (!pointTarget) return;
            targetX = pointTarget->x;
            targetY = pointTarget->y;
        }

        const double dx = targetX - target.x;
        const double dy = targetY - target.y;
        const double angle = 90 - std::atan2(dy, dx) * (180.0 / M_PI);
        target.setDirection(angle);
    }

    inline void glide(RenderedTarget& target, const std::any& seconds, const std::any& x, const std::any& y) {
        // Stub
    }

    inline void glideTo(RenderedTarget& target, const std::any& seconds, const std::any& targetName) {
        // Stub
    }

    inline void setRotationStyle(RenderedTarget& target, const RotationStyle style) {
        if (target.visible) g_redrawRequested = true;
        target.rotationStyle = style;
    }

    inline void changeX(RenderedTarget& target, const std::any& dx) {
        target.setXY(target.x + Cast::toNumber(dx), target.y);
    }

    inline void setX(RenderedTarget& target, const std::any& x) {
        target.setXY(Cast::toNumber(x), target.y);
    }

    inline void changeY(RenderedTarget& target, const std::any& dy) {
        target.setXY(target.x, target.y + Cast::toNumber(dy));
    }

    inline void setY(RenderedTarget& target, const std::any& y) {
        target.setXY(target.x, Cast::toNumber(y));
    }

    inline double getX(const RenderedTarget& target) {
        return limitPrecision(target.x);
    }

    inline double getY(const RenderedTarget& target) {
        return limitPrecision(target.y);
    }

    inline double getDirection(const RenderedTarget& target) {
        return target.direction;
    }
}