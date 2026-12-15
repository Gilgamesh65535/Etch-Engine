#include "Sprite.hpp"

#include "Globals.hpp"
#include "Runtime.hpp"

Variable* Target::lookupVariableById(const std::string& id) {
    // Try target's own variables first
    auto it = variables.find(id);
    if (it != variables.end()) return &it->second;

    // Then the Stage's variables (the globals), unless we ARE the Stage
    Target* stage = g_scene->getTargetForStage();  // RenderedTarget* converts to Target* automatically
    if (stage && stage != this) {
        auto stageIt = stage->variables.find(id);
        if (stageIt != stage->variables.end()) return &stageIt->second;
    }

    return nullptr;
}

const Variable* Target::lookupVariableById(const std::string& id) const {
    // Try target's own variables first
    auto it = variables.find(id);
    if (it != variables.end()) return &it->second;

    // Then the Stage's variables (the globals), unless we ARE the Stage
    const Target* stage = g_scene->getTargetForStage();  // RenderedTarget* converts to Target* automatically
    if (stage && stage != this) {
        auto stageIt = stage->variables.find(id);
        if (stageIt != stage->variables.end()) return &stageIt->second;
    }

    return nullptr;
}

Variable* Target::lookupVariableByNameAndType(const std::string& name, std::string type, bool skipStage) {
    for (auto& [varId, var] : variables) {
        if (var.name == name && var.type == type) {
            return &var;
        }
    }

    // In Scratch this also does && if !isStage, but we can't do that here so hopefully it works right
    if (!skipStage && g_scene) {
        RenderedTarget* stageTarget = g_scene->getTargetForStage();
        if (stageTarget) {
            for (auto& [varId, var] : stageTarget->variables) {
                if (var.name == name && var.type == type) {
                    return &var;
                }
            }
        }
    }

    return nullptr;
}

const Variable* Target::lookupVariableByNameAndType(const std::string& name, std::string type, bool skipStage) const {
    for (const auto& [varId, var] : variables) {
        if (var.name == name && var.type == type) {
            return &var;
        }
    }

    // In Scratch this also does && if !isStage, but we can't do that here so hopefully it works right
    if (!skipStage && g_scene) {
        RenderedTarget* stageTarget = g_scene->getTargetForStage();
        if (stageTarget) {
            for (const auto& [varId, var] : stageTarget->variables) {
                if (var.name == name && var.type == type) {
                    return &var;
                }
            }
        }
    }

    return nullptr;
}