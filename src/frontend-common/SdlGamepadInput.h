#pragma once
#include <array>

#include "frontend-common/GamepadInput.h"

// Gamepads pela API GameController do SDL2
// SDL. open(), poll() e buttons() devem ser chamados SEMPRE na mesma thread.
class SdlGamepadInput : public GamepadInput
{
    public:
        ~SdlGamepadInput() override { close(); }

        bool open(std::string* error = nullptr) override;
        void close() override;

        std::vector<Change> poll() override;
        uint8_t buttons(int slot) const override;

    private:
        void attach(int deviceIndex, std::vector<Change>& changes);
        void detach(int32_t instanceId, std::vector<Change>& changes);

        struct Slot
        {
            void*       controller = nullptr;   // SDL_GameController*
            int32_t     instanceId = -1;        // SDL_JoystickID
            std::string name;
        };

        std::array<Slot, SLOT_COUNT> pads;
        bool initialized = false;
};
