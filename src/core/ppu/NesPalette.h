#pragma once
#include <array>
#include <cstdint>

#include "core/ppu/FrameBuffer.h"

struct Rgb
{
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

// Converte as cores da PPU (NesColour) para RGB, incluindo a ênfase
class NesPalette
{
    public:
        NesPalette();

        Rgb rgb(NesColour colour) const { return table[colour & 0x1FF]; }

    private:
        static constexpr uint16_t COLOUR_COUNT = 64 * 8;   // 64 cores x 8 combinações de ênfase
        static constexpr float    ATTENUATION  = 0.816f;   // Fator aproximado do 2C02 NTSC

        std::array<Rgb, COLOUR_COUNT> table;
};
