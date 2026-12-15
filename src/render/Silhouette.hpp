#pragma once

#include <cstdint>
#include <memory>
#include <vector>

struct Silhouette {
    int width = 0, height = 0;
    std::vector<uint32_t> bits;  // 1 bit per pixel, row-major: bit index = y * width + x

    bool solid(int x, int y) const {  // For collision detection
        if (x < 0 || y < 0 || x >= width || y >= height) return false;
        const size_t i = static_cast<size_t>(y) * width + x;
        return (bits[i >> 5] >> (i & 31)) & 1u;
    }
    static std::shared_ptr<Silhouette> fromRGBA(const uint8_t* pixels, int w, int h, int pitch);
};

inline std::shared_ptr<Silhouette> Silhouette::fromRGBA(const uint8_t* pixels, int w, int h, int pitch) {
    auto sil = std::make_shared<Silhouette>();
    if (w <= 0 || h <= 0 || !pixels) return sil;  // Empty mask, nothing is solid

    sil->width = w;
    sil->height = h;
    sil->bits.assign((static_cast<size_t>(w) * h + 31) / 32, 0u);

    for (int y = 0; y < h; ++y) {
        const uint8_t* row = pixels + static_cast<size_t>(y) * pitch;  // Rows can be padded, so use pitch
        for (int x = 0; x < w; ++x) {
            if (row[x * 4 + 3] > 0) {  // Alpha is byte 3 in RGBA32
                const size_t i = static_cast<size_t>(y) * w + x;
                sil->bits[i >> 5] |= (1u << (i & 31));
            }
        }
    }
    return sil;
}