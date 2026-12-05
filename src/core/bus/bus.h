#pragma once
#include <cstdint>
#include <array>
#include <memory>
#include "core/cpu/R2A03.h"
#include "core/ppu/R2C02.h"
#include "core/apu/Apu.h"
#include "core/bus/OamDma.h"
#include "core/input/InputDevice.h"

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

        Apu&         getApu()       { return apu; }
        const Apu&   getApu() const { return apu; }

    public: // Leitura e escrita
        void    cpuWrite(uint16_t addr, uint8_t data);
        uint8_t cpuRead(uint16_t addr, bool bReadOnly = false);

    public: // Cartucho
        void insertCartridge(const std::shared_ptr<CartridgePort>& cartridge);

    public: // Portas de controle (0 = $4016, 1 = $4017); nullptr desconecta
        static constexpr uint8_t INPUT_PORTS = 2;
        void connectInput(uint8_t port, const std::shared_ptr<InputDevice>& device);

    public: // Controle do sistema
        void     reset();
        void     clock();       // Um ciclo da PPU (a CPU anda a cada 3)
        uint32_t getSystemClockCounter() const { return systemClockCounter; }
        bool     isDmaActive() const            { return dma.isActive(); }

    private:
        void    dmaCycle();
        uint8_t readInput(uint8_t port, bool bReadOnly);

    private:
        R2A03 cpu;
        R2C02 ppu;
        Apu   apu;

        std::array<uint8_t, 2048> cpuRam; // 2KB de RAM do CPU
        std::shared_ptr<CartridgePort> cart;

        OamDma dma;

        static constexpr uint8_t DMC_STALL_CYCLES = 4;
        uint8_t dmcStall = 0;

        std::array<std::shared_ptr<InputDevice>, INPUT_PORTS> inputs;

        uint32_t systemClockCounter = 0;
};
