#pragma once
#include <atomic>
#include <cstdint>

#include "core/input/InputDevice.h"

// Controle padrão do NES

class StandardController : public InputDevice
{
    public:
        // Ordem em que os botões são entregues ao console
        enum Button : uint8_t
        {
            A      = 0x01,
            B      = 0x02,
            Select = 0x04,
            Start  = 0x08,
            Up     = 0x10,
            Down   = 0x20,
            Left   = 0x40,
            Right  = 0x80,
        };

        void    setButton(Button button, bool pressed);
        void    setButtons(uint8_t state) { buttons = state; }
        uint8_t getButtons() const        { return buttons; }

    private: // Acesso apenas por InputDevice
        void    strobe(bool active) override;
        uint8_t read() override;
        uint8_t peek() const override;

    private:
        std::atomic<uint8_t> buttons{0x00};
        uint8_t shifter = 0x00;     // Cópia dos botões sendo lida em série
        bool    strobing = false;   
};
