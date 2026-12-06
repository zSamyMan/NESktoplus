#pragma once
#include <array>
#include <cstdint>

#include "frontend-common/GamepadControl.h"

// Mapeamento configurável: controle do gamepad -> botão do controle do NES
struct GamepadBindings
{
    static constexpr int BUTTON_COUNT = 8;      // Ordem do StandardController: A, B, Select, Start, ↑, ↓, ←, →

    std::array<GamepadControl, BUTTON_COUNT> buttons{};
    bool stickAsDpad = true;                    // Analógico esquerdo repete o direcional

    // Botões do NES pressionados, no formato de StandardController::Button
    uint8_t toNes(GamepadState state) const;

    static GamepadBindings defaults();
};
