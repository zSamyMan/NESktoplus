#pragma once
#include <cstdint>
#include <string>

// Controles de um gamepad no layout padrão (estilo Xbox), nomeados pela posição.
// Independente do SDL: é o vocabulário usado nas configurações e nos mapeamentos.
enum class GamepadControl : uint8_t
{
    None,
    South, East, West, North,           // A, B, X, Y no controle do Xbox
    Back, Guide, Start,
    LeftStick, RightStick,              // Clique dos analógicos
    LeftShoulder, RightShoulder,
    DpadUp, DpadDown, DpadLeft, DpadRight,
    LeftStickUp, LeftStickDown, LeftStickLeft, LeftStickRight,
    RightStickUp, RightStickDown, RightStickLeft, RightStickRight,
    LeftTrigger, RightTrigger,
    Count
};

// Controles pressionados: um bit por GamepadControl
using GamepadState = uint32_t;
static_assert(int(GamepadControl::Count) <= 32, "GamepadState precisa de um bit por controle");

constexpr GamepadState bitOf(GamepadControl control)
{
    return control == GamepadControl::None ? 0 : GamepadState(1) << unsigned(control);
}

constexpr bool isPressed(GamepadState state, GamepadControl control) { return (state & bitOf(control)) != 0; }

namespace GamepadControls
{
    const char*    id(GamepadControl control);      // Nome estável, gravado nas configurações
    GamepadControl fromId(const std::string& id);   // None se desconhecido
    const char*    label(GamepadControl control);   // Nome para exibição
    GamepadControl first(GamepadState state);       // Primeiro controle do conjunto (None se vazio)
}
