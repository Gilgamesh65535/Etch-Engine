#pragma once

#include <cstdint>

struct Effects {
    float color = 0.0f;
    float fisheye = 0.0f;
    float whirl = 0.0f;
    float pixelate = 0.0f;
    float mosaic = 0.0f;
    float brightness = 0.0f;
    float ghost = 0.0f;
};

enum class RotationStyle : uint8_t {
    ALL_AROUND,
    LEFT_RIGHT,
    DONT_ROTATE
};