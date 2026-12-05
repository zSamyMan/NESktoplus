#pragma once
#include <array>
#include <cstdint>

#include "LayerPixel.h"
#include "ObjectAttributeMemory.h"

class PpuMemory;

// Camada de sprites: ao fim de cada linha escolhe até 8 sprites da OAM para
// a linha seguinte (OAM secundária) e busca seus padrões.
class SpriteLayer
{
    public:
        static constexpr uint8_t MAX_PER_LINE = 8;

        explicit SpriteLayer(const PpuMemory& memory) : memory(memory) {}

        void reset();

        // Prepara os sprites que aparecem na linha após "scanline"
        void prepareNextLine(const ObjectAttributeMemory& oam, int16_t scanline,
                             uint8_t height, uint16_t patternBase8x8);

        SpritePixel output(uint16_t x) const;

        bool    overflowed() const { return overflow; }
        uint8_t lineCount() const  { return count; }

    private:
        struct LineSprite
        {
            SpriteEntry entry;
            uint8_t     patternLow   = 0x00;   // Já invertidos se flipHorizontal
            uint8_t     patternHigh  = 0x00;
            bool        isSpriteZero = false;
        };

        uint16_t patternAddress(const SpriteEntry& sprite, uint8_t row,
                                uint8_t height, uint16_t patternBase8x8) const;
        static uint8_t reverseBits(uint8_t value);

        const PpuMemory& memory;

        std::array<LineSprite, MAX_PER_LINE> sprites;
        uint8_t count    = 0;
        bool    overflow = false;
};
