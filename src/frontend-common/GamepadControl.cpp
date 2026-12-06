#include "frontend-common/GamepadControl.h"

namespace
{
    struct Names
    {
        const char* id;
        const char* label;
    };

    // Mesma ordem do enum GamepadControl
    constexpr Names NAMES[int(GamepadControl::Count)] =
    {
        { "None",            "Nenhum"                    },
        { "South",           "A"                         },
        { "East",            "B"                         },
        { "West",            "X"                         },
        { "North",           "Y"                         },
        { "Back",            "Back / Select"             },
        { "Guide",           "Guide"                     },
        { "Start",           "Start"                     },
        { "LeftStick",       "Clique do Analógico Esq."  },
        { "RightStick",      "Clique do Analógico Dir."  },
        { "LeftShoulder",    "Ombro Esquerdo (LB)"       },
        { "RightShoulder",   "Ombro Direito (RB)"        },
        { "DpadUp",          "Direcional Cima"           },
        { "DpadDown",        "Direcional Baixo"          },
        { "DpadLeft",        "Direcional Esquerda"       },
        { "DpadRight",       "Direcional Direita"        },
        { "LeftStickUp",     "Analógico Esq. Cima"       },
        { "LeftStickDown",   "Analógico Esq. Baixo"      },
        { "LeftStickLeft",   "Analógico Esq. Esquerda"   },
        { "LeftStickRight",  "Analógico Esq. Direita"    },
        { "RightStickUp",    "Analógico Dir. Cima"       },
        { "RightStickDown",  "Analógico Dir. Baixo"      },
        { "RightStickLeft",  "Analógico Dir. Esquerda"   },
        { "RightStickRight", "Analógico Dir. Direita"    },
        { "LeftTrigger",     "Gatilho Esquerdo (LT)"     },
        { "RightTrigger",    "Gatilho Direito (RT)"      },
    };

    bool valid(GamepadControl control) { return int(control) < int(GamepadControl::Count); }
}

const char* GamepadControls::id(GamepadControl control)
{
    return valid(control) ? NAMES[int(control)].id : NAMES[0].id;
}

GamepadControl GamepadControls::fromId(const std::string& id)
{
    for (int i = 0; i < int(GamepadControl::Count); i++)
        if (id == NAMES[i].id) return GamepadControl(i);
    return GamepadControl::None;
}

const char* GamepadControls::label(GamepadControl control)
{
    return valid(control) ? NAMES[int(control)].label : NAMES[0].label;
}

GamepadControl GamepadControls::first(GamepadState state)
{
    for (int i = 1; i < int(GamepadControl::Count); i++)
        if (isPressed(state, GamepadControl(i))) return GamepadControl(i);
    return GamepadControl::None;
}
