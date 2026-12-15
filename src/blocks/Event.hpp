#pragma once

#include <unordered_map>
#include "Globals.hpp"
#include "HatType.hpp"
#include "Sequencer.hpp"

namespace Event {
    inline void broadcast(const std::string& eventName) {
        Sequencer::startHats(
            HatType::WHEN_BROADCAST_RECEIVED,
            {{"BROADCAST_OPTION", eventName}}
        );
    }

    inline ThreadStatus broadcastAndWait(Thread& thread, const std::string& eventName) {
        if (thread.waitingForScriptIds.empty()) {
            // First call: start the hats and save which script IDs were spawned
            auto spawnedIds = Sequencer::startHats(
                HatType::WHEN_BROADCAST_RECEIVED,
                {{"BROADCAST_OPTION", eventName}}
            );
            if (spawnedIds.empty()) {
                return ThreadStatus::RUNNING;  // Nothing started, nothing to wait for
            }
            thread.waitingForScriptIds = spawnedIds;
        }

        // Check if any spawned threads are still alive
        bool anyAlive = false;
        for (int id : thread.waitingForScriptIds) {
            for (const auto& t : threads) {
                if (t->scriptId == id) { anyAlive = true; break; }
            }
            if (anyAlive) break;
        }

        if (!anyAlive) {
            thread.waitingForScriptIds.clear();
            return ThreadStatus::RUNNING;  // Done waiting, continue
        }

        return ThreadStatus::YIELD;  // Still waiting, try again next pass
    }
}