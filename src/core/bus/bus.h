#pragma once
#include <cstdint>
#include <array>
#include <memory>
#include "core/cpu/R2A03.h"
#include "core/ppu/R2C02.h"
#include "core/bus/OamDma.h"

class Bus
{
    public:
        Bus();
        ~Bus();

    public: // Dispositivos conectados no barramento
        R2A03&       getCpu()       { return cpu; }
        const R2A03& getCpu() const { return cpu; }

        R2C02&       getPpu()       { return ppu; }
        const R2C02& getPpu() const { return ppu; }

    public: // Leitura e escrita
        void    cpuWrite(uint16_t addr, uint8_t data);
        uint8_t cpuRead(uint16_t addr, bool bReadOnly = false);

    public: // Cartucho
        void insertCartridge(const std::shared_ptr<CartridgePort>& cartridge);

    public: // Controle do sistema
        void     reset();
        void     clock();       // Um ciclo da PPU (a CPU anda a cada 3)
        uint32_t getSystemClockCounter() const { return systemClockCounter; }
        bool     isDmaActive() const            { return dma.isActive(); }

    private:
        void dmaCycle();

    private:
        R2A03 cpu;
        R2C02 ppu;

        std::array<uint8_t, 2048> cpuRam; // 2KB de RAM do CPU
        std::shared_ptr<CartridgePort> cart;

        OamDma dma;

        uint32_t systemClockCounter = 0;
};
