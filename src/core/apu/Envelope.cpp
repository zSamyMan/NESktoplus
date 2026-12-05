#include "core/apu/Envelope.h"

void Envelope::write(uint8_t data)
{
    loop     = data & 0x20;
    constant = data & 0x10;
    volume   = data & 0x0F;
}

void Envelope::clock()
{
    if (start)
    {
        start   = false;
        decay   = 15;
        divider = volume;
        return;
    }

    if (divider > 0)
    {
        divider--;
        return;
    }

    divider = volume;
    if (decay > 0)  decay--;
    else if (loop)  decay = 15;
}
