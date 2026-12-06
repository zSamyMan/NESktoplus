#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "frontend-common/GamepadControl.h"

// Cada gamepad ocupa uma vaga: vaga 0 = porta 1, vaga 1 = porta 2.
class GamepadInput
{
    public:
        static constexpr int SLOT_COUNT = 2;

        struct Change
        {
            int         slot;
            bool        connected;
            std::string name;
        };

        virtual ~GamepadInput() = default;

        virtual bool open(std::string* error = nullptr) = 0;
        virtual void close() = 0;

        // Lê os eventos pendentes e atualiza o estado
        virtual std::vector<Change> poll() = 0;

        // Controles pressionados na vaga (vazio se não houver gamepad nela)
        virtual GamepadState state(int slot) const = 0;
        virtual std::string  name(int slot) const = 0;
};
