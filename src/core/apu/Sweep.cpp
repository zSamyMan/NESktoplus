#include "core/apu/Sweep.h"

void Sweep::write(uint8_t data)
{
    enabled       = data & 0x80;
    dividerPeriod = (data >> 4) & 0x07;
    negate        = data & 0x08;
    shift         = data & 0x07;
    reload        = true;
}

uint16_t Sweep::clock(uint16_t period)
{
    uint16_t result = period;
    if (divider == 0 && enabled && shift > 0 && !muting(period))
        result = target(period);

    if (divider == 0 || reload)
    {
        divider = dividerPeriod;
        reload  = false;
    }
    else
        divider--;

    return result;
}

bool Sweep::muting(uint16_t period) const
{
    return period < 8 || target(period) > 0x7FF;
}

uint16_t Sweep::target(uint16_t period) const
{
    int change = period >> shift;
    if (!negate)
        return period + change;

    int result = period - change - (mode == Negate::OnesComplement ? 1 : 0);
    return result < 0 ? 0 : result;
}
