#pragma once
#include <cstdint>
#include <cstddef>

// Contrato dos mappers. O mapper é o circuito do cartucho que traduz um
// endereço vindo de um barramento (CPU ou PPU) para uma posição dentro das
// memórias PRG ou CHR. Cada placa (NROM, MMC1, UxROM...) tem o seu.
//
// Os métodos devolvem true se o mapper reivindica o endereço; nesse caso
// "mapped" recebe o deslocamento correspondente dentro da memória do cartucho.
class Mapper
{
    public:
        Mapper(size_t prgSize, size_t chrSize, bool chrIsRam)
            : prgSize(prgSize), chrSize(chrSize), chrIsRam(chrIsRam) {}

        virtual ~Mapper() = default;

        virtual bool cpuMapRead(uint16_t addr, uint32_t& mapped) const = 0;
        virtual bool cpuMapWrite(uint16_t addr, uint32_t& mapped) = 0;

        virtual bool ppuMapRead(uint16_t addr, uint32_t& mapped) const = 0;
        virtual bool ppuMapWrite(uint16_t addr, uint32_t& mapped) = 0;

    protected:
        size_t prgSize;
        size_t chrSize;
        bool   chrIsRam;
};
