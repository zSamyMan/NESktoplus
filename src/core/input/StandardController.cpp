#include "core/input/StandardController.h"

void StandardController::setButton(Button button, bool pressed)
{
    if (pressed) buttons |= button;
    else         buttons &= uint8_t(~button);
}

void StandardController::strobe(bool active)
{
    if (strobing)
        shifter = buttons;
    strobing = active;
}

uint8_t StandardController::read()
{
    if (strobing)
        return buttons & 0x01;

    uint8_t bit = shifter & 0x01;
    shifter = (shifter >> 1) | 0x80;
    return bit;
}

uint8_t StandardController::peek() const
{
    return strobing ? (buttons & 0x01) : (shifter & 0x01);
}
