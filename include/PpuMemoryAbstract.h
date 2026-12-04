#pragma once
#include <cstdint>

// Contrato de leitura do barramento da PPU ($0000-$3FFF), usado pelas
// camadas de renderização sem depender da classe R2C02.
class PpuMemory
{
    public:
        virtual ~PpuMemory() = default;

        virtual uint8_t ppuRead(uint16_t addr) const = 0;
};
