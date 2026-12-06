#include "frontend-common/SdlGamepadInput.h"

#include "core/input/StandardController.h"

#define SDL_MAIN_HANDLED    // Ver SdlAudioOutput.cpp
#include <SDL.h>

namespace
{
    using Button = StandardController::Button;

    // Mapeamento por posição: A do NES no botão da direita, B no de baixo
    // Outros botões repetem B e A
    struct ButtonMap
    {
        SDL_GameControllerButton pad;
        Button                   nes;
    };

    constexpr ButtonMap BUTTONS[] =
    {
        { SDL_CONTROLLER_BUTTON_B,          Button::A      },
        { SDL_CONTROLLER_BUTTON_Y,          Button::A      },
        { SDL_CONTROLLER_BUTTON_A,          Button::B      },
        { SDL_CONTROLLER_BUTTON_X,          Button::B      },
        { SDL_CONTROLLER_BUTTON_BACK,       Button::Select },
        { SDL_CONTROLLER_BUTTON_START,      Button::Start  },
        { SDL_CONTROLLER_BUTTON_DPAD_UP,    Button::Up     },
        { SDL_CONTROLLER_BUTTON_DPAD_DOWN,  Button::Down   },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT,  Button::Left   },
        { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, Button::Right  },
    };

    constexpr Sint16 STICK_THRESHOLD = 16000;   // ~50% de deadzone

    SDL_GameController* asController(void* handle) { return static_cast<SDL_GameController*>(handle); }
}

bool SdlGamepadInput::open(std::string* error)
{
    close();

    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    // Sem janela do SDL, o foco é decidido pelo Qt
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    // Controles da Nintendo seguem a posição dos botões
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");

    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
    {
        if (error) *error = SDL_GetError();
        return false;
    }
    initialized = true;
    return true;    // Os gamepads já conectados chegam como eventos no primeiro poll()
}

void SdlGamepadInput::close()
{
    if (!initialized) return;
    for (Slot& slot : pads)
    {
        if (slot.controller) SDL_GameControllerClose(asController(slot.controller));
        slot = Slot{};
    }
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    initialized = false;
}

std::vector<GamepadInput::Change> SdlGamepadInput::poll()
{
    std::vector<Change> changes;
    if (!initialized) return changes;

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_CONTROLLERDEVICEADDED)
            attach(event.cdevice.which, changes);       // which = índice do dispositivo
        else if (event.type == SDL_CONTROLLERDEVICEREMOVED)
            detach(event.cdevice.which, changes);       // which = id da instância
    }
    return changes;
}

uint8_t SdlGamepadInput::buttons(int slot) const
{
    if (slot < 0 || slot >= SLOT_COUNT || !pads[slot].controller) return 0x00;
    SDL_GameController* pad = asController(pads[slot].controller);

    uint8_t state = 0x00;
    for (const ButtonMap& map : BUTTONS)
        if (SDL_GameControllerGetButton(pad, map.pad))
            state |= map.nes;

    // Analógico esquerdo funciona como D-pad
    const Sint16 x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
    const Sint16 y = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
    if (x < -STICK_THRESHOLD) state |= Button::Left;
    if (x >  STICK_THRESHOLD) state |= Button::Right;
    if (y < -STICK_THRESHOLD) state |= Button::Up;
    if (y >  STICK_THRESHOLD) state |= Button::Down;
    return state;
}

void SdlGamepadInput::attach(int deviceIndex, std::vector<Change>& changes)
{
    const SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(deviceIndex);
    for (const Slot& slot : pads)
        if (slot.controller && slot.instanceId == id) return;   // Já conectado

    for (int i = 0; i < SLOT_COUNT; i++)
    {
        if (pads[i].controller) continue;
        SDL_GameController* pad = SDL_GameControllerOpen(deviceIndex);
        if (!pad) return;

        const char* name = SDL_GameControllerName(pad);
        pads[i] = { pad, id, name ? name : "Gamepad" };
        changes.push_back({ i, true, pads[i].name });
        return;
    }
    // Sem vaga livre: o gamepad é ignorado até uma vaga ser liberada
}

void SdlGamepadInput::detach(int32_t instanceId, std::vector<Change>& changes)
{
    for (int i = 0; i < SLOT_COUNT; i++)
    {
        if (!pads[i].controller || pads[i].instanceId != instanceId) continue;
        SDL_GameControllerClose(asController(pads[i].controller));
        changes.push_back({ i, false, pads[i].name });
        pads[i] = Slot{};
        return;
    }
}
