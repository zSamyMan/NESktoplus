#pragma once
#include <cstdint>

// Registrador de deslocamento de 16 bits: o byte alto é o tile sendo
// desenhado e o byte baixo é o próximo tile, já carregado.
class ShiftRegister
{
    public:
        void reload(uint8_t value) { bits = (bits & 0xFF00) | value; }
        void shift()               { bits <<= 1; }
        void clear()               { bits = 0x0000; }

        // Bit do pixel atual, deslocado pelo fine X (0-7)
        uint8_t bitAt(uint8_t fineX) const { return (bits >> (15 - fineX)) & 0x01; }

    private:
        uint16_t bits = 0x0000;
};
