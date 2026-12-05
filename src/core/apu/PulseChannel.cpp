#include "core/apu/PulseChannel.h"

const uint8_t PulseChannel::DUTY[4][8] =
{
    { 0, 1, 0, 0, 0, 0, 0, 0 },
    { 0, 1, 1, 0, 0, 0, 0, 0 },
    { 0, 1, 1, 1, 1, 0, 0, 0 },
    { 1, 0, 0, 1, 1, 1, 1, 1 },
};

// Registradores: 0 = DDLC VVVV, 1 = varredura, 2 = período (baixo), 3 = LLLL Lttt
void PulseChannel::writeRegister(uint8_t reg, uint8_t data)
{
    switch (reg & 0x03)
    {
        case 0:
            duty = data >> 6;
            length.setHalt(data & 0x20);
            envelope.write(data);
            break;
        case 1:
            sweep.write(data);
            break;
        case 2:
            timer.setPeriod((timer.getPeriod() & 0x0700) | data);
            break;
        case 3:
            timer.setPeriod((timer.getPeriod() & 0x00FF) | ((data & 0x07) << 8));
            length.load(data >> 3);
            step = 0;
            envelope.restart();
            break;
    }
}

void PulseChannel::clockTimer()
{
    oddCycle = !oddCycle;
    if (oddCycle && timer.clock())
        step = (step + 1) & 0x07;
}

void PulseChannel::clockQuarterFrame()
{
    envelope.clock();
}

void PulseChannel::clockHalfFrame()
{
    length.clock();
    timer.setPeriod(sweep.clock(timer.getPeriod()));
}

uint8_t PulseChannel::output() const
{
    if (!length.active() || sweep.muting(timer.getPeriod()) || !DUTY[duty][step])
        return 0;
    return envelope.output();
}
