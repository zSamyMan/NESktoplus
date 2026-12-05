#pragma once
#include <array>
#include <cstdint>

#include "core/ppu/LayerPixel.h"
#include "core/ppu/SpriteEvaluator.h"

class PpuMemory;

// Camada de sprites: nos ciclos 257-320 busca os padrões dos sprites
// escolhidos pelo SpriteEvaluator (um slot a cada 8 ciclos) e, na linha
// seguinte, fornece o pixel de sprite de cada coluna.
class SpriteLayer
{
    public:
        static constexpr uint8_t MAX_PER_LINE = SpriteEvaluator::MAX_PER_LINE;

        explicit SpriteLayer(const PpuMemory& memory) : memory(memory) {}

        void reset();

        // Busca o padrão do sprite no "slot" da OAM secundária
        void fetch(uint8_t slot, const SpriteEvaluator& evaluator, int16_t scanline,
                   uint8_t height, uint16_t patternBase8x8);

        SpritePixel output(uint16_t x) const;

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
        uint8_t count = 0;
};
