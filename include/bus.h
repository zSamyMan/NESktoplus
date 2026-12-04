#pragma once
#include <cstdint>
#include <array>
#include "R2A03.h"

class Bus
{
    public:
        Bus();
        ~Bus();

    public: // Dispositivos conectados no barramento
        R2A03 cpu;

        std::array<uint8_t, 64 * 1024 > ram; //Mock da RAM

    public: // Leitura e escrita
        void write(uint16_t addr, uint8_t data);
        uint8_t read(uint16_t addr, bool bReadOnly = false);
};