#pragma once

#include <chrono>
#include "Asset.hpp"
#include "render/TargetProperties.hpp"

class Scene;  // Forward declaration of Scene so IPlatform.hpp can include it without circular dependency

class IPlatform {
public:
    virtual ~IPlatform() = default;

    virtual double getDeltaTime() const = 0;  // Returns the time in seconds since the last frame (used for sequencer)

    // Initializes the platform
    // For example, on Windows/Linux, this would initialize SDL2
    // On something like GameCube/Wii, this would initialize the GX graphics library and other necessary subsystems
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // TODO: Dynamic loading/unloading would be useful for platforms with less RAM, maybe make a LoadAsset() and UnloadAsset() function later
    virtual bool loadAllAssets(Scene& scene) = 0; // Load all assets (images, sounds, etc.) into memory

    // Application management
    virtual void pollEvents() = 0;
    virtual bool shouldClose() const = 0;

    // TEMPORARY: Super simple sound player that is probably not how Scratch actually does it, but it's a start
    virtual void platformPlaySound(const std::string& soundName) = 0;

    // Sensing io stuff, like mouse position, keyboard input, etc. will be handled by the platform
    virtual double getMouseX() = 0;
    virtual double getMouseY() = 0;
    virtual bool getMouseDown() = 0;
    virtual bool getKeyPressed(const std::string& key) = 0;
    virtual std::chrono::system_clock::time_point getCurrentDateTime() = 0;

    // Pen stuff
    virtual void initPen() = 0;
    virtual void penStamp(const CostumeAsset& costume, double x, double y, double size, double direction,
                          RotationStyle rotationStyle = RotationStyle::ALL_AROUND,
                          const Effects& effects = Effects()) = 0;

    // Rendering stuff
    virtual void beginFrame() = 0;
    virtual void renderScene(const Scene& scene) = 0;
    virtual void waitForNextFrame() = 0;
    virtual void endFrame() = 0;
};