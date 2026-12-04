#pragma once
#include <cstdint>

// Pixel produzido por uma camada de renderização (background ou sprites)
struct LayerPixel
{
    uint8_t pixel   = 0;   // 0-3; 0 é transparente
    uint8_t palette = 0;   // 0-3

    bool isOpaque() const { return pixel != 0; }
};
