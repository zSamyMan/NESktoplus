#include "core/apu/NoiseChannel.h"

const uint16_t NoiseChannel::PERIODS[16] =
{
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068,
};

// Registradores: 0 = --LC VVVV, 1 = sem uso, 2 = M--- PPPP, 3 = LLLL L---
void NoiseChannel::writeRegister(uint8_t reg, uint8_t data)
{
    switch (reg & 0x03)
    {
        case 0:
            length.setHalt(data & 0x20);
            envelope.write(data);
            break;
        case 2:
            shortMode = data & 0x80;
            timer.setPeriod(PERIODS[data & 0x0F] - 1);
            break;
        case 3:
            length.load(data >> 3);
            envelope.restart();
            break;
    }
}

// Realimentação: bit 0 XOR bit 1 (ou bit 6 no modo curto), inserida no bit 14
void NoiseChannel::clockTimer()
{
    if (!timer.clock())
        return;

    uint16_t feedback = (shiftRegister ^ (shiftRegister >> (shortMode ? 6 : 1))) & 0x01;
    shiftRegister = (shiftRegister >> 1) | (feedback << 14);
}

uint8_t NoiseChannel::output() const
{
    if ((shiftRegister & 0x01) || !length.active())
        return 0;
    return envelope.output();
}
