#include "frontend-common/GamepadBindings.h"

#include "core/input/StandardController.h"

uint8_t GamepadBindings::toNes(GamepadState state) const
{
    uint8_t nes = 0x00;
    for (int b = 0; b < BUTTON_COUNT; b++)
        if (isPressed(state, buttons[b]))
            nes |= uint8_t(1 << b);

    if (stickAsDpad)
    {
        using B = StandardController::Button;
        if (isPressed(state, GamepadControl::LeftStickUp))    nes |= B::Up;
        if (isPressed(state, GamepadControl::LeftStickDown))  nes |= B::Down;
        if (isPressed(state, GamepadControl::LeftStickLeft))  nes |= B::Left;
        if (isPressed(state, GamepadControl::LeftStickRight)) nes |= B::Right;
    }
    return nes;
}

// Por posição: A do NES no botão da direita e B no de baixo, como no controle original
GamepadBindings GamepadBindings::defaults()
{
    using C = GamepadControl;
    GamepadBindings bindings;
    bindings.buttons = { C::East, C::South, C::Back, C::Start,
                         C::DpadUp, C::DpadDown, C::DpadLeft, C::DpadRight };
    return bindings;
}
