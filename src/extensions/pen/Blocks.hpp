#pragma once

#include "Globals.hpp"
#include "Sprite.hpp"

namespace Pen {
    inline void stamp(RenderedTarget& target) {
        const CostumeAsset& costume = target.sprite->costumes[target.currentCostume];

        g_platform->penStamp(costume, target.x, target.y, target.size, target.direction,
                            target.rotationStyle, target.effects);
    }
}