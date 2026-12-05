#include "core/cartridge/Mapper000.h"

bool Mapper000::cpuMapRead(uint16_t addr, uint32_t& mapped) const
{
    if (addr >= 0x8000)
    {
        // Com 16 KB, $C000-$FFFF espelha $8000-$BFFF
        mapped = (addr - 0x8000) % prgSize;
        return true;
    }
    return false;
}

bool Mapper000::cpuMapWrite(uint16_t, uint32_t&)
{
    // A PRG do NROM é somente leitura e não há registradores de banco
    return false;
}

bool Mapper000::ppuMapRead(uint16_t addr, uint32_t& mapped) const
{
    if (addr <= 0x1FFF)
    {
        mapped = addr % chrSize;
        return true;
    }
    return false;
}

bool Mapper000::ppuMapWrite(uint16_t addr, uint32_t& mapped)
{
    // Só é possível escrever na CHR quando ela é RAM
    if (addr <= 0x1FFF && chrIsRam)
    {
        mapped = addr % chrSize;
        return true;
    }
    return false;
}
