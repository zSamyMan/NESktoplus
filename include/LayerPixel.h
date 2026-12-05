#pragma once
#include <cstdint>

// Pixel produzido por uma camada de renderização
struct LayerPixel
{
    uint8_t pixel   = 0;   // 0-3; 0 é transparente
    uint8_t palette = 0;   // 0-3 background, 4-7 sprites

    bool isOpaque() const { return pixel != 0; }
};

// Pixel de sprite: carrega também a prioridade e a identificação do sprite 0
struct SpritePixel : LayerPixel
{
    bool behindBackground = false;
    bool isSpriteZero     = false;
};
