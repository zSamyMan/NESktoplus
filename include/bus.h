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
        R2A03&       getCpu()       { return cpu; }
        const R2A03& getCpu() const { return cpu; }

    public: // Leitura e escrita
        void    write(uint16_t addr, uint8_t data);
        uint8_t read(uint16_t addr, bool bReadOnly = false) const;

    private:
        R2A03 cpu;

        std::array<uint8_t, 64 * 1024> ram; // Mock da RAM
};
