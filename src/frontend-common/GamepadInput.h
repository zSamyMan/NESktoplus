#pragma once
#include <cstdint>
#include <string>
#include <vector>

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

        // Botões pressionados na vaga, no formato de StandardController::Button
        virtual uint8_t buttons(int slot) const = 0;
};
