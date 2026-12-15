#pragma once

#include "EngineConfig.hpp"

class Scene;
class IPlatform;

extern double g_timer;
extern bool g_redrawRequested;

extern EngineConfig g_config;

extern Scene* g_scene;
extern IPlatform* g_platform;