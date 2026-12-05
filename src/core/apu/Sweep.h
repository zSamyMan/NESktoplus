#pragma once
#include <cstdint>

// Varredura de frequência dos canais de pulso (clock de meio quadro).
// Os dois pulsos diferem só na negação: complemento de um (pulso 1) ou de dois (pulso 2).
class Sweep
{
    public:
        enum class Negate { OnesComplement, TwosComplement };

        explicit Sweep(Negate mode) : mode(mode) {}

        void write(uint8_t data);               // EPPP NSSS
        uint16_t clock(uint16_t period);        // Devolve o período (talvez alterado)
        bool muting(uint16_t period) const;     // Silencia mesmo com a varredura desligada

    private:
        uint16_t target(uint16_t period) const;

        Negate  mode;
        bool    enabled       = false;
        bool    negate        = false;
        bool    reload        = false;
        uint8_t dividerPeriod = 0;
        uint8_t divider       = 0;
        uint8_t shift         = 0;
};
