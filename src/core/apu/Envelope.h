#pragma once
#include <cstdint>

// Volume do canal: constante ou decaindo de 15 a 0 (clock de quarto de quadro)
class Envelope
{
    public:
        void write(uint8_t data);       // --LC VVVV: loop, volume constante, volume/período
        void restart() { start = true; }
        void clock();

        uint8_t output() const { return constant ? volume : decay; }

    private:
        bool    start    = false;
        bool    loop     = false;
        bool    constant = false;
        uint8_t volume   = 0;
        uint8_t divider  = 0;
        uint8_t decay    = 0;
};
