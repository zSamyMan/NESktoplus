#pragma once
#include <cstdint>

// Contador de duração: silencia o canal quando chega a zero (clock de meio quadro)
class LengthCounter
{
    public:
        void setEnabled(bool value);            // Desabilitar zera o contador
        void setHalt(bool value) { halt = value; }
        void load(uint8_t index);               // Índice de 5 bits na tabela
        void clock();

        bool active() const { return value > 0; }

    private:
        static const uint8_t TABLE[32];

        uint8_t value   = 0;
        bool    enabled = false;
        bool    halt    = false;
};
