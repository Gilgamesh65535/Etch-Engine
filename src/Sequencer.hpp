#pragma once

#include <memory>
#include <unordered_map>
#include <vector>

#include "HatType.hpp"
#include "Runtime.hpp"
#include "Thread.hpp"

class Scene;

static constexpr double WORK_TIME = 0.75 * (1.0 / 30.0);

namespace Sequencer {
    void stepAllThreads(double dt);

    std::vector<int> startHats(
        HatType type,
        const std::unordered_map<std::string, std::string>& optMatchFields = {},
        RenderedTarget* optTarget = nullptr
    );
}

extern std::vector<std::unique_ptr<Thread>> threads;