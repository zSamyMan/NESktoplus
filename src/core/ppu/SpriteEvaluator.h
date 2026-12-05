#pragma once
#include <array>
#include <cstdint>

#include "core/ppu/ObjectAttributeMemory.h"

// Avaliação de sprites ciclo a ciclo, como no 2C02:
//   ciclos 1-64:   OAM secundária preenchida com $FF
//   ciclos 65-256: OAM primária percorrida, até 8 sprites copiados para a secundária
// Depois de 8 sprites, a busca por overflow reproduz o bug do hardware
// (o índice do byte avança junto com o do sprite).
class SpriteEvaluator
{
    public:
        static constexpr uint8_t MAX_PER_LINE = 8;

        // Um ciclo da linha "scanline", avaliando para a linha seguinte
        void clock(const ObjectAttributeMemory& oam, uint16_t cycle, int16_t scanline, uint8_t height);

        uint8_t     count() const              { return found; }
        SpriteEntry sprite(uint8_t slot) const;
        bool        spriteZeroIncluded() const { return zeroIncluded; }
        bool        overflowDetected() const   { return overflow; }

    private:
        enum class State
        {
            CopyY,          // Lê o Y do sprite n e testa se está na linha
            CopyRest,       // Copia os 3 bytes restantes do sprite encontrado
            OverflowCheck,  // 8 encontrados: testa OAM[n][m] como Y (bugado)
            Done,
        };

        void startLine();
        void step(const ObjectAttributeMemory& oam, int16_t scanline, uint8_t height);
        void nextSprite();
        static bool inRange(uint8_t y, int16_t scanline, uint8_t height);

        std::array<uint8_t, MAX_PER_LINE * 4> secondary{};

        State   state = State::Done;
        uint8_t n = 0;              // Sprite na OAM primária
        uint8_t m = 0;              // Byte dentro do sprite
        uint8_t found = 0;
        bool    zeroIncluded = false;
        bool    overflow = false;
};
