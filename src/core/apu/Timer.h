#pragma once
#include <cstdint>

// Divisor de frequência dos canais: conta de "period" até 0 e recarrega
class Timer
{
    public:
        void     setPeriod(uint16_t value) { period = value; }
        uint16_t getPeriod() const         { return period; }

        // Devolve true quando recarrega (o canal avança um passo)
        bool clock()
        {
            if (counter > 0) { counter--; return false; }
            counter = period;
            return true;
        }

    private:
        uint16_t period  = 0;
        uint16_t counter = 0;
};
