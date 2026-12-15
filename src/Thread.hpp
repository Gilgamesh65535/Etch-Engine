#pragma once

#include <any>
#include <chrono>
#include <cstdint>
#include <functional>
#include <vector>

#include "HatType.hpp"

class RenderedTarget;
class Thread;

enum class ThreadStatus : uint8_t {
    RUNNING,
    YIELD,  // Stop for this pass, but continue next pass
    YIELD_TICK,  // Yield for until next frame
    DONE,
};

struct LoopFrame {
    int loopState;  // Which loop we're inside of (so nested loops work)
    int iterations;  // How many left (-1 = infinite/while)
};

struct CallFrame {
    std::function<ThreadStatus(Thread&)> script;  // The caller's script
    int state;  // Where to resume it
    std::vector<LoopFrame> loopStack;
    std::vector<std::any> params;
    bool calleeWarp = false;
};

// Scratch threads are weird cause they're not like the traditional definition of a thread in a normal programming language,
// it's just a collection of blocks executed in order until they yield or finish
class Thread {
public:
    ThreadStatus status = ThreadStatus::RUNNING;
    HatType hatType;
    int state = 0;  // Which step of the script we're on
    bool isKilled = false;
    int scriptId = -1;
    std::vector<int> waitingForScriptIds;

    RenderedTarget* target = nullptr;  // Which sprite instance owns this thread

    double waitTimer = 0.0; // Used by "wait X seconds"

    std::vector<LoopFrame> loopStack;  // Used by loops to keep track of where to jump back to when the loop continues

    // The actual script function that will be executed
    std::function<ThreadStatus(Thread&)> script;

    // For procedures
    std::vector<CallFrame> callStack;
    std::vector<std::any> params;

    // For warp mode procedures (no yielding)
    int warpDepth = 0;  // 0 while inside a warp procedure
    std::chrono::steady_clock::time_point warpStart;  // Start of the step's 500ms budget
    bool warpShouldContinue() const {  // true = don't yield, keep going
        if (warpDepth <= 0) return false;
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - warpStart).count() <= 0.5;
    }
};