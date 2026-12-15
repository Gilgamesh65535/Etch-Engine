#pragma once

namespace Procedures {
    inline void call(Thread& t, ThreadStatus (*fn)(Thread&), int resumeState, std::vector<std::any> args, bool warp = false) {
        t.callStack.push_back({t.script, resumeState, std::move(t.loopStack), std::move(t.params)});
        t.callStack.back().calleeWarp = warp;
        t.loopStack.clear();
        t.params = std::move(args);
        t.script = fn;
        t.state = 0;
        if (warp) {
            if (t.warpDepth == 0) {  // Only set it on the first warp entry
                t.warpStart = std::chrono::steady_clock::now();
            }
            t.warpDepth++;
        }
    }
}