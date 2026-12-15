#pragma once

#include <cstdint>
#include <vector>

class RenderedTarget;

namespace Collision {
    bool isTouchingClones(const RenderedTarget& self, const std::vector<const RenderedTarget*>& candidates);
    bool cloneTouching(const RenderedTarget& self, double centerX = 0.0, double centerY = 0.0,
                       double touchWidth = 0.0, double touchHeight = 0.0);
}