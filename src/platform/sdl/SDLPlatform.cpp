#include "SDLPlatform.hpp"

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

SDL_Texture* SDLPlatform::getSvgTexture(const CostumeAsset& c, double sizeScale) {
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

double SDLPlatform::getDeltaTime() const {
    Uint64 currentFrameTime = SDL_GetPerformanceCounter();
    double deltaTime = (double)(currentFrameTime - lastFrameTime) / SDL_GetPerformanceFrequency();
    lastFrameTime = currentFrameTime;
    return deltaTime;
}

bool SDLPlatform::initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        return false;
    }
    
    // Initialize SDL_image for PNG and JPG support
    int imgFlags = IMG_INIT_PNG | IMG_INIT_JPG;
    int imgResult = IMG_Init(imgFlags);
    if ((imgResult & imgFlags) != imgFlags) {
        return false;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");  // Makes the rendering look fancier (anti-aliasing)

    // Initialize SDL_mixer for sound support
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        return false;
    }

    // Create a window
    window = SDL_CreateWindow("Scratch", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, g_config.stageWidth, g_config.stageHeight, SDL_WINDOW_SHOWN);
    if (!window) {
        return false;
    }

    // Create a renderer with hardware acceleration and vsync
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) {
        SDL_DestroyWindow(window);
        window = nullptr;
        SDL_Quit();
        return false;
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);  // White background, just like Scratch

    lastFrameTime = SDL_GetPerformanceCounter();  // So the first call to GetDeltaTime() returns a reasonable value

    return true;
}

void SDLPlatform::shutdown() {
    if (renderer) {  // Stop renderer
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }

    if (window) {  // Stop window
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    for (auto& [k, t] : svgTextures) SDL_DestroyTexture(t);  // Free all cached SVG textures
    svgTextures.clear();
    SvgRasterizer::clear();

    for (auto& [name, tex] : textures) {  // Free all textures
        SDL_DestroyTexture(tex);
    }
    textures.clear();

    for (auto& [name, chunk] : sounds) {  // Free all sounds
        Mix_FreeChunk(chunk);
    }
    sounds.clear();

    SDL_Quit();
}

bool SDLPlatform::loadAllAssets(Scene& scene) {
    // Check if ./assets exists
    if (!std::filesystem::exists("assets") || !std::filesystem::is_directory("assets")) {
        return true;  // No assets directory found, but this isn't a fatal error, just means no assets to load
    }

    // Get a list of everything in ./assets
    std::vector<std::string> assetFiles;
    for (const auto& entry : std::filesystem::directory_iterator("assets")) {
        if (entry.is_regular_file()) {
            assetFiles.push_back(entry.path().string());
        }
    }

    // Image and sound formats accepted by Scratch; TODO: Verify which formats are actually accepted by Scratch
    static constexpr std::array<std::string_view, 2> IMAGE_FORMATS = { ".png", ".jpg" };
    static constexpr std::array<std::string_view, 2> SOUND_FORMATS = { ".wav", ".mp3" };

    // Load each asset file into memory, sorting images into VRAM and sounds into RAM
    for (const auto& file : assetFiles) {
        if (std::filesystem::path(file).extension() == ".svg") {
            const std::string name = std::filesystem::path(file).stem().string();
            SvgRasterizer::SvgInfo info;
            if (!SvgRasterizer::loadFile(name, file, info)) continue;

            // Build the collision mask once per asset, at the costume's native size
            std::shared_ptr<Silhouette> sil;
            RasterImage img;
            if (SvgRasterizer::rasterize(name, static_cast<int>(info.width), static_cast<int>(info.height), img)) {
                sil = Silhouette::fromRGBA(img.rgba.data(), img.width, img.height, img.width * 4);
            }

            for (auto& spritePtr : scene.sprites)
                for (auto& costume : spritePtr->costumes)
                    if (costume.assetId == name) {
                        costume.width  = info.width;
                        costume.height = info.height;
                        costume.rotationCenterX = (costume.rotationCenterX - info.viewBoxX) * info.scale;
                        costume.rotationCenterY = (costume.rotationCenterY - info.viewBoxY) * info.scale;
                        costume.silhouette = sil;
                    }
            continue;
        }
        if (std::find(IMAGE_FORMATS.begin(), IMAGE_FORMATS.end(), std::filesystem::path(file).extension().string()) != IMAGE_FORMATS.end()) {
            // Load image into VRAM
            SDL_Surface* surface = IMG_Load(file.c_str());
            if (!surface) continue;
            // Create a silhouette for collision detection
            SDL_Surface* rgba = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
            std::shared_ptr<Silhouette> sil;
            if (rgba) {
                sil = Silhouette::fromRGBA(static_cast<const uint8_t*>(rgba->pixels), rgba->w, rgba->h, rgba->pitch);
                SDL_FreeSurface(rgba);
            }
            // Create a texture from the surface (this copies the pixels into VRAM)
            SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_FreeSurface(surface);
            if (!texture) continue;
            // Store it by filename
            std::string name = std::filesystem::path(file).stem().string(); // "cat" from ./assets/cat.png
            textures[name] = texture;
            // Store the width and height of the texture
            int w, h;
            SDL_QueryTexture(texture, NULL, NULL, &w, &h);
            // Find matching costume and store dimensions
            for (auto& spritePtr : scene.sprites) {
                for (auto& costume : spritePtr->costumes) {
                    if (costume.assetId == name) {
                        costume.width = static_cast<uint32_t>(w);
                        costume.height = static_cast<uint32_t>(h);
                        costume.silhouette = sil;
                    }
                }
            }
        }
        if (std::find(SOUND_FORMATS.begin(), SOUND_FORMATS.end(), std::filesystem::path(file).extension().string()) != SOUND_FORMATS.end()) {
            Mix_Chunk* chunk = Mix_LoadWAV(file.c_str());
            if (!chunk) continue;
            // Store it by filename
            std::string name = std::filesystem::path(file).stem().string(); // "meow" from ./assets/meow.mp3
            sounds[name] = chunk;
        }
    }

    return true;
}

void SDLPlatform::pollEvents() {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT)
            should_close = true;
    }
}

bool SDLPlatform::shouldClose() const {
    return should_close;
}

// TEMPORARY: Super simple sound player that is probably not how Scratch actually does it, but it's a start
void SDLPlatform::platformPlaySound(const std::string& assetId) {
    auto it = sounds.find(assetId);
    if (it == sounds.end()) {
        std::cout << "Sound not loaded: " << assetId << "\n";
        return;
    }
    if (Mix_PlayChannel(-1, it->second, 0) < 0)
        std::cout << "Mix_PlayChannel failed: " << Mix_GetError() << "\n";
}

double SDLPlatform::getMouseX() {
    int x = 0, y = 0; // Use rounded float if we upgrade to SDL3
    SDL_GetMouseState(&x, &y);
    x = std::clamp(x, 0, g_config.stageWidth);  // Clamp to stage width
    x -= g_config.stageWidth / 2;  // Convert to Scratch coordinates
    return static_cast<double>(x);
}

double SDLPlatform::getMouseY() {
    int x = 0, y = 0; // Use rounded float if we upgrade to SDL3
    SDL_GetMouseState(&x, &y);
    y = std::clamp(y, 0, g_config.stageHeight);  // Clamp to stage height
    y *= -1;  // Invert Y axis to match Scratch coordinates
    y += g_config.stageHeight / 2;  // Convert to Scratch coordinates
    return static_cast<double>(y);
}


bool SDLPlatform::getMouseDown() {
    const Uint32 buttons = SDL_GetMouseState(nullptr, nullptr);
    return (buttons & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK)) != 0;
}

bool SDLPlatform::getKeyPressed(const std::string& key) {
    const Uint8* state = SDL_GetKeyboardState(nullptr);
    SDL_Scancode scancode = SDL_GetScancodeFromName(key.c_str());
    if (scancode == SDL_SCANCODE_UNKNOWN) {
        return false;  // Key not recognized
    }
    return state[scancode] != 0;
}

std::chrono::system_clock::time_point SDLPlatform::getCurrentDateTime() {
    return std::chrono::system_clock::now();
}

void SDLPlatform::beginFrame() {
    frameStart = SDL_GetPerformanceCounter();
    SDL_RenderClear(renderer);
}

void SDLPlatform::initPen() {
    penTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, g_config.stageWidth, g_config.stageHeight);

    // Set the blend mode to blend so that we can draw with transparency
    SDL_SetTextureBlendMode(penTexture, SDL_ComposeCustomBlendMode(
        SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
        SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD));

    // A new target texture contains garbage, so clear it to transparent
    SDL_SetRenderTarget(renderer, penTexture);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    SDL_SetRenderTarget(renderer, nullptr);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
}

void SDLPlatform::penStamp(const CostumeAsset& costume, double x, double y, double size, double direction,
                           RotationStyle rotationStyle, const Effects& effects) {
    if (!penTexture) initPen();  // Only create the pen when the project uses it
    if (!penTexture) return;  // Creation failed

    SDL_SetRenderTarget(renderer, penTexture);  // Paint on the pen canvas...
    drawCostume(costume, x, y, size, direction, rotationStyle, effects);
    SDL_SetRenderTarget(renderer, nullptr);  // ... then back to the window
}

void SDLPlatform::renderScene(const Scene& scene) {
    for (const auto& spritePtr : scene.sprites) {
        const Sprite& sprite = *spritePtr;

        for (const auto& clonePtr : sprite.clones) {
            const RenderedTarget& clone = *clonePtr;
            if (!clone.visible) continue;  // Skip invisible clones
            if (clone.currentCostume >= clone.sprite->costumes.size()) continue;

            drawCostume(clone.sprite->costumes[clone.currentCostume],
                        clone.x, clone.y, clone.size, clone.direction,
                        clone.rotationStyle, clone.effects);
        }

        // Right after the stage is drawn, draw the pen, so every sprite after it ends up on top
        if (penTexture && !sprite.clones.empty() && sprite.clones[0]->isStage) {
            SDL_RenderCopy(renderer, penTexture, nullptr, nullptr);
        }
    }
}

void SDLPlatform::waitForNextFrame() {
    double elapsed = (double)(SDL_GetPerformanceCounter() - lastFrameTime) / SDL_GetPerformanceFrequency();
    double timeToWait = targetFrameTime - elapsed;
    if (timeToWait > 0) {
        SDL_Delay(static_cast<Uint32>(timeToWait * 1000.0));  // Convert seconds to milliseconds
    }
}

void SDLPlatform::endFrame() {
    SDL_RenderPresent(renderer);
}

void SDLPlatform::drawCostume(const CostumeAsset& costume, double x, double y, double size,
                              double direction, RotationStyle rotationStyle, const Effects& effects) {
    if (costume.width == 0 || costume.height == 0) return;  // Asset never loaded

    // Stage pixels per costume pixel
    const double scale = size / 100.0 / costume.bitmapResolution;

    // Find the texture for this costume
    SDL_Texture* texture = nullptr;
    if (costume.dataFormat == "svg") {
        texture = getSvgTexture(costume, scale);
        if (texture) SDL_SetTextureScaleMode(texture, SDL_ScaleModeLinear);
    } else {
        auto it = textures.find(costume.assetId);
        if (it != textures.end()) texture = it->second;
        if (texture) SDL_SetTextureScaleMode(texture, SDL_ScaleModeNearest);
    }
    if (!texture) return;  // Texture not found

    const double halfW = g_config.stageWidth / 2.0;
    const double halfH = g_config.stageHeight / 2.0;

    // Rotation center, in stage pixels
    const double cx = costume.rotationCenterX * scale;
    const double cy = costume.rotationCenterY * scale;

    const bool flip = rotationStyle == RotationStyle::LEFT_RIGHT && direction < 0.0;
    const double angle = rotationStyle == RotationStyle::ALL_AROUND ? direction - 90.0 : 0.0;

    SDL_FRect dst;
    dst.w = static_cast<float>(costume.width * scale);
    dst.h = static_cast<float>(costume.height * scale);
    const double pivotX = flip ? dst.w - cx : cx;
    dst.x = static_cast<float>(halfW + x - pivotX);
    dst.y = static_cast<float>(halfH - y - cy);
    SDL_FPoint pivot = { static_cast<float>(pivotX), static_cast<float>(cy) };

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    const double ghost = std::clamp(static_cast<double>(effects.ghost), 0.0, 100.0);
    SDL_SetTextureAlphaMod(texture, static_cast<Uint8>(std::round((1.0 - ghost / 100.0) * 255.0)));

    SDL_RenderCopyExF(renderer, texture, nullptr, &dst, angle, &pivot,
                      flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}