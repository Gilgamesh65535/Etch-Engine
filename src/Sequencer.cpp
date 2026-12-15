#include "Sequencer.hpp"

#include <algorithm>
#include <chrono>
#include "Globals.hpp"
#include "js/JSLib.hpp"

extern Scene* g_scene;

std::vector<std::unique_ptr<Thread>> threads;

namespace Sequencer {
    static ThreadStatus runThread(Thread& t) {
        ThreadStatus s = t.script(t);
        while (!t.isKilled) {
            if (s == ThreadStatus::RUNNING) {
                s = t.script(t);
            } else if (s == ThreadStatus::DONE && !t.callStack.empty()) {
                CallFrame f = std::move(t.callStack.back());
                t.callStack.pop_back();
                if (f.calleeWarp) t.warpDepth--;
                t.script = std::move(f.script);
                t.state = f.state;
                t.loopStack = std::move(f.loopStack);
                t.params = std::move(f.params);
                s = t.script(t);
            } else {
                break;
            }
        }
        return s;
    }

    void stepAllThreads(double dt) {
        // Wait timers tick once per FRAME, not once per pass
        for (auto& t : threads)
            if (t->waitTimer > 0.0) t->waitTimer = std::max(0.0, t->waitTimer - dt);

        const auto start = std::chrono::steady_clock::now();
        auto elapsed = [&] {
            return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        };

        size_t numActive = SIZE_MAX;
        bool ranFirstTick = false;

        // Reset warp timers for all threads, so that the 500ms budget starts from the beginning of this step
        for (auto& t : threads) {
            if (t->warpDepth > 0)
                t->warpStart = std::chrono::steady_clock::now();
        }

        while (!threads.empty() &&
            numActive > 0 &&
            elapsed() < WORK_TIME &&
            ( // g_turboMode ||
            !g_redrawRequested )) {

            numActive = 0;
            bool stopped = false;

            // Index loop: scripts can call startHats(), which push_back()s
            for (size_t i = 0; i < threads.size(); i++) {
                Thread& t = *threads[i];  // Thread objects are heap-allocated, so this stays valid

                if (t.isKilled || t.status == ThreadStatus::DONE) { stopped = true; continue; }

                // Clear last frame's YIELD_TICK on the first pass only
                if (t.status == ThreadStatus::YIELD_TICK && !ranFirstTick)
                    t.status = ThreadStatus::RUNNING;

                if (t.status == ThreadStatus::RUNNING || t.status == ThreadStatus::YIELD)
                    t.status = runThread(t);

                // YIELD = "step me again next pass", so it still counts as active
                if (t.status == ThreadStatus::RUNNING || t.status == ThreadStatus::YIELD) numActive++;
                if (t.isKilled || t.status == ThreadStatus::DONE) stopped = true;
            }
            ranFirstTick = true;

            if (stopped) {
                threads.erase(std::remove_if(threads.begin(), threads.end(),
                    [](const std::unique_ptr<Thread>& t) {
                        return t->isKilled || t->status == ThreadStatus::DONE;
                    }), threads.end());
            }
        }
    }

    std::vector<int> startHats(HatType requestedHatOpcode,
                const std::unordered_map<std::string, std::string>& optMatchFields,
                RenderedTarget* optTarget) {
        std::vector<int> spawnedScriptIds;

        auto it = g_scene->hatScripts.find(requestedHatOpcode);
        if (it == g_scene->hatScripts.end()) return spawnedScriptIds;

        for (const auto& hatScript : it->second) {
            Sprite* owner = hatScript.target->sprite;
            if (!owner) continue;

            bool matched = true;
            for (const auto& [field, value] : optMatchFields) {
                auto fieldIt = hatScript.matchFields.find(field);
                if (fieldIt == hatScript.matchFields.end() ||
                    JS::toLowerCase(fieldIt->second) != JS::toLowerCase(value)) {
                    matched = false;
                    break;
                }
            }
            if (!matched) continue;

            for (const auto& clonePtr : owner->clones) {
                RenderedTarget* t = clonePtr.get();

                if (optTarget && t != optTarget) continue;

                if (hatRestartsThreads(requestedHatOpcode)) {
                    for (auto& thread : threads) {
                        if (thread->target == t && thread->scriptId == hatScript.id) {
                            thread->isKilled = true;
                        }
                    }
                }

                auto newThread = std::make_unique<Thread>();
                newThread->hatType = requestedHatOpcode;
                newThread->target = t;
                newThread->script = hatScript.script;
                newThread->scriptId = hatScript.id;
                threads.push_back(std::move(newThread));

                spawnedScriptIds.push_back(hatScript.id);
            }
        }

        return spawnedScriptIds;
    }

    /*
        auto it = g_scene->hatScripts.find(requestedHatOpcode);
        if (it != g_scene->hatScripts.end()) {
            // If the hat type restarts threads, kill all existing threads of that type
            if (hatRestartsThreads(requestedHatOpcode)) {
                for (auto& thread : threads) {
                    if (thread->hatType == requestedHatOpcode) {
                        thread->isKilled = true;
                    }
                }
            }
            for (const auto& hatScript : it->second) {
                auto newThread = std::make_unique<Thread>();
                newThread->hatType = requestedHatOpcode;
                newThread->target = hatScript.target;
                newThread->script = hatScript.script;
                threads.push_back(std::move(newThread));
            }
        }
    }
        */
}