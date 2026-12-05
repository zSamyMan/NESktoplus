#include "core/apu/LengthCounter.h"

const uint8_t LengthCounter::TABLE[32] =
{
    10, 254, 20,  2, 40,  4, 80,  6, 160,  8, 60, 10, 14, 12, 26, 14,
    12,  16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30,
};

void LengthCounter::setEnabled(bool value)
{
    enabled = value;
    if (!enabled)
        this->value = 0;
}

void LengthCounter::load(uint8_t index)
{
    if (enabled)
        value = TABLE[index & 0x1F];
}

void LengthCounter::clock()
{
    if (!halt && value > 0)
        value--;
}
