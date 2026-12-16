#include "OGCPlatform.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include "Globals.hpp"
#include "render/Silhouette.hpp"
#include "render/SvgRasterizer.hpp"
#include "render/TargetProperties.hpp"
#include "Runtime.hpp"
#include "Sprite.hpp"

static Uint64 lastFrameTime = 0;

SDL_Texture* OGCPlatform::getSvgTexture(const CostumeAsset& c, double sizeScale) {
    const double qs = SvgRasterizer::quantizeScale(sizeScale);
    const int w = static_cast<int>(std::lround(c.width * qs));
    const int h = static_cast<int>(std::lround(c.height * qs));
    const std::string key = c.assetId + "@" + std::to_string(w) + "x" + std::to_string(h);

    auto cached = svgTextures.find(key);
    if (cached != svgTextures.end()) return cached->second;

    RasterImage img;
    if (!SvgRasterizer::rasterize(c.assetId, w, h, img)) return nullptr;

    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(
        img.rgba.data(), img.width, img.height, 32, img.width * 4, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return nullptr;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);  // Copies the pixels
    SDL_FreeSurface(surface);

    svgTextures[key] = tex;  // TODO: Eviction
    return tex;
}

double OGCPlatform::getDeltaTime() const {
}

bool OGCPlatform::initialize() {
}

void OGCPlatform::shutdown() {
}

bool OGCPlatform::loadAllAssets(Scene& scene) {
}

void OGCPlatform::pollEvents() {
}

bool OGCPlatform::shouldClose() const {
}

// TEMPORARY: Super simple sound player that is probably not how Scratch actually does it, but it's a start
void OGCPlatform::platformPlaySound(const std::string& assetId) {
}

double OGCPlatform::getMouseX() {
}

double OGCPlatform::getMouseY() {
}

bool OGCPlatform::getMouseDown() {
}

bool OGCPlatform::getKeyPressed(const std::string& key) {
}

std::chrono::system_clock::time_point OGCPlatform::getCurrentDateTime() {
    return std::chrono::system_clock::now();
}

void OGCPlatform::beginFrame() {
}

void OGCPlatform::initPen() {
}

void OGCPlatform::penStamp(const CostumeAsset& costume, double x, double y, double size, double direction,
                           RotationStyle rotationStyle, const Effects& effects) {
}

void OGCPlatform::renderScene(const Scene& scene) {
}

void OGCPlatform::waitForNextFrame() {
}

void OGCPlatform::endFrame() {
}

void OGCPlatform::drawCostume(const CostumeAsset& costume, double x, double y, double size,
                              double direction, RotationStyle rotationStyle, const Effects& effects) {
}