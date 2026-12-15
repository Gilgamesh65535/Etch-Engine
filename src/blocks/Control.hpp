#pragma once

#include "Sequencer.hpp"
#include "util/Cast.hpp"

namespace Control {
    inline void stop(Thread& currentThread, const std::string& option) {
        if (option == "all") {
            // Kill every thread, including this one
            for (auto& t : threads) {
                t->isKilled = true;
            }
        } else if (option == "other scripts in sprite" || option == "other scripts in stage") {
            // Kill all threads belonging to the same sprite, except this one
            for (auto& t : threads) {
                if (t.get() != &currentThread && t->target->sprite == currentThread.target->sprite) {
                    t->isKilled = true;
                }
            }
        } else if (option == "this script") {
            // Just kill the current thread
            // currentThread.isKilled = true;

            // "this script" has nothing to do here. The `return ThreadStatus::DONE;` the generator emits next ends it
        }
    }

    inline void createClone(RenderedTarget& target, const std::any& cloneOption) {
        std::string cloneOptionStr = Cast::toString(cloneOption);
        RenderedTarget* cloneTarget = nullptr;
        if (cloneOptionStr == "_myself_") {
            cloneTarget = &target;  // Create a clone of the current target
        } else {
            cloneTarget = g_scene->getSpriteTargetByName(cloneOptionStr);
        }

        if (!cloneTarget) return;

        RenderedTarget* newClone = cloneTarget->makeClone();  // Create a new clone of the target
        if (newClone) {
            newClone->goBehindOther(cloneTarget);  // Position the new clone behind the original target
            Sequencer::startHats(HatType::WHEN_START_AS_CLONE, {}, newClone);
        }
    }

    inline void deleteClone(RenderedTarget& target) {
        if (target.isOriginal) return;  // Can't delete original
        target.dispose();
    }
}