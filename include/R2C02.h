#pragma once
#include <cstdint>
#include <memory>

class Bus;
class CartridgePort;

class R2C02
{
    // Só o barramento conecta a PPU, acessa seus registradores e a faz avançar
    friend class Bus;

    public:
        R2C02();
        ~R2C02();

    private:
        uint8_t tblName[2][1024]; // 2KB de memória de nome (Name Table)
        uint8_t tblPalette[32];   // 32 bytes de memória de paleta

        void connectBus(Bus* bus) { this->bus = bus; }

        // Comunicação com o barramento da CPU (registradores $2000-$2007)
        uint8_t cpuRead(uint16_t addr, bool bReadOnly = false) const;
        void    cpuWrite(uint16_t addr, uint8_t data);

        // Comunicação com o barramento da PPU ($0000-$3FFF)
        uint8_t ppuRead(uint16_t addr, bool bReadOnly = false) const;
        void    ppuWrite(uint16_t addr, uint8_t data);

        void connectCartridge(const std::shared_ptr<CartridgePort>& cartridge);
        void clock();

        // Tradução de endereços internos da PPU
        uint8_t  nameTableIndex(uint16_t addr) const;
        uint16_t paletteIndex(uint16_t addr) const;

    private:
        std::shared_ptr<CartridgePort> cart;
        Bus* bus = nullptr;
};
