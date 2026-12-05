#pragma once
#include "core/cartridge/Mappers.h"

// Mapper 000 (NROM): sem troca de bancos.
//   CPU $8000-$FFFF -> PRG ROM (16 KB espelhados duas vezes, ou 32 KB)
//   PPU $0000-$1FFF -> CHR ROM (ou CHR RAM, se o cartucho não tiver ROM)
class Mapper000 : public Mapper
{
    public:
        using Mapper::Mapper;

        bool cpuMapRead(uint16_t addr, uint32_t& mapped) const override;
        bool cpuMapWrite(uint16_t addr, uint32_t& mapped) override;

        bool ppuMapRead(uint16_t addr, uint32_t& mapped) const override;
        bool ppuMapWrite(uint16_t addr, uint32_t& mapped) override;
};
