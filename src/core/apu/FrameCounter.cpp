#include "core/apu/FrameCounter.h"

void FrameCounter::reset()
{
    cycle = 0;
    fiveStep = false;
    irqInhibit = false;
    irq = false;
}

// O modo de 5 passos gera quarto e meio quadro imediatamente
uint8_t FrameCounter::write(uint8_t data)
{
    fiveStep   = data & 0x80;
    irqInhibit = data & 0x40;
    if (irqInhibit)
        irq = false;

    cycle = 0;
    return fiveStep ? (QUARTER_FRAME | HALF_FRAME) : NONE;
}

uint8_t FrameCounter::clock()
{
    cycle++;
    switch (cycle)
    {
        case 7457:  return QUARTER_FRAME;
        case 14913: return QUARTER_FRAME | HALF_FRAME;
        case 22371: return QUARTER_FRAME;
        case 29829:
            if (fiveStep) return NONE;
            if (!irqInhibit) irq = true;
            return QUARTER_FRAME | HALF_FRAME;
        case 29830:
            if (!fiveStep) cycle = 0;
            return NONE;
        case 37281: return QUARTER_FRAME | HALF_FRAME;
        case 37282:
            cycle = 0;
            return NONE;
        default:    return NONE;
    }
}
