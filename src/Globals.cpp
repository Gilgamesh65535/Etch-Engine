#include "Globals.hpp"

#include "EngineConfig.hpp"
#include "Runtime.hpp"
#include "Sequencer.hpp"

double g_timer = 0.0;
bool g_redrawRequested = false;

EngineConfig g_config;

Scene* g_scene = nullptr;
IPlatform* g_platform = nullptr;