#include "core/apu/TriangleChannel.h"

// Registradores: 0 = CRRR RRRR, 1 = sem uso, 2 = período (baixo), 3 = LLLL Lttt
void TriangleChannel::writeRegister(uint8_t reg, uint8_t data)
{
    switch (reg & 0x03)
    {
        case 0:
            control      = data & 0x80;
            linearReload = data & 0x7F;
            length.setHalt(control);
            break;
        case 2:
            timer.setPeriod((timer.getPeriod() & 0x0700) | data);
            break;
        case 3:
            timer.setPeriod((timer.getPeriod() & 0x00FF) | ((data & 0x07) << 8));
            length.load(data >> 3);
            linearReloadFlag = true;
            break;
    }
}

// O timer anda a cada ciclo da CPU. Períodos < 2 (ultrassônicos) param a
// sequência para evitar ruído de aliasing.
void TriangleChannel::clockTimer()
{
    if (timer.clock() && length.active() && linearCounter > 0 && timer.getPeriod() >= 2)
        step = (step + 1) & 0x1F;
}

void TriangleChannel::clockQuarterFrame()
{
    if (linearReloadFlag)        linearCounter = linearReload;
    else if (linearCounter > 0)  linearCounter--;

    if (!control)
        linearReloadFlag = false;
}

// 15, 14, ..., 0, 0, 1, ..., 15
uint8_t TriangleChannel::output() const
{
    return step < 16 ? 15 - step : step - 16;
}
