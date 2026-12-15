#include "Runtime.hpp"

#include <unordered_map>

const int MAX_CLONES = 300;  // Scratch has a hard limit of 300 clones

void Scene::addSprite(std::unique_ptr<Sprite> sprite) {
    sprites.push_back(std::move(sprite));
}

void Scene::registerHat(HatType type, HatScript hat, const std::unordered_map<std::string, std::string>& matchFields) {
    hat.id = nextScriptId++;
    hat.matchFields = matchFields;
    hatScripts[type].push_back(hat);
}

RenderedTarget* Scene::getSpriteTargetByName(const std::string& name) {
    for (const auto& spritePtr : sprites) {
        if (spritePtr->name == name && spritePtr->clones.size() > 0) {
            return spritePtr->clones[0].get();
        }
    }
    return nullptr;  // No sprite with that name found
}

RenderedTarget* Scene::getTargetForStage() {
    for (const auto& spritePtr : sprites) {
        if (spritePtr->clones.size() > 0 && spritePtr->clones[0]->isStage) {
            return spritePtr->clones[0].get();
        }
    }
    return nullptr;  // No stage found, which should never happen ever
}

double Scene::moveLayerOrder(RenderedTarget& target, double delta) {
    auto it = std::find_if(sprites.begin(), sprites.end(),
        [&](const std::unique_ptr<Sprite>& p) { return p.get() == target.sprite; });
    if (it == sprites.end()) return -1;

    const int oldIndex = static_cast<int>(it - sprites.begin());
    auto sp = std::move(*it);
    sprites.erase(it);

    const int size = static_cast<int>(sprites.size());
    const double wanted = oldIndex + delta;

    int newIndex;
    if (wanted > size) {
        newIndex = size;  // Covers +Infinity for front
    } else if (wanted <= 0) {  // Covers -Infinity for back
        newIndex = (size > 0 && !sprites[0]->clones.empty() && sprites[0]->clones[0]->isStage) ? 1 : 0;
    } else {
        newIndex = static_cast<int>(wanted);
    }

    sprites.insert(sprites.begin() + newIndex, std::move(sp));
    return static_cast<double>(newIndex);  // Return as a double cause Scratch uses JS number
}

bool Scene::clonesAvailable() {
    int totalClones = 0;
    for (const auto& spritePtr : sprites) {
        totalClones += static_cast<int>(spritePtr->clones.size());
    }
    return totalClones < MAX_CLONES;
}