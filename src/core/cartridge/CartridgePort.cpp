#include "core/cartridge/CartridgePort.h"
#include "core/cartridge/Mapper000.h"

#include <cstring>
#include <filesystem>
#include <fstream>

CartridgePort::CartridgePort(const std::string& fileName)
{
    // O nome chega em UTF-8; u8path garante a conversão correta no Windows
    std::ifstream file(std::filesystem::u8path(fileName), std::ifstream::binary);
    if (!file.is_open())
        return;     // status = FileNotFound

    // Cabeçalho

    Header header;
    static_assert(sizeof(Header) == 16, "o cabeçalho iNES tem exatamente 16 bytes");

    loadStatus = Status::NotNesFile;
    if (!file.read(reinterpret_cast<char*>(&header), sizeof(Header)))
        return;

    if (std::memcmp(header.name, "NES\x1A", 4) != 0)
        return;     // Não é um arquivo .nes

    // O trainer (512 bytes, raramente usado) fica entre o cabeçalho e a PRG
    if (header.flags6 & 0x04)
        file.seekg(TRAINER_SIZE, std::ios_base::cur);

    mirror = (header.flags6 & 0x01) ? Mirroring::Vertical : Mirroring::Horizontal;

    // Formato do arquivo: iNES antigo, iNES 1.0 ou NES 2.0
    format = detectFormat(header);

    size_t prg_bytes = 0;
    size_t chr_bytes = 0;

    switch (format)
    {
        case FileFormat::ArchaicINES:
            // Bytes 7..15 não são confiáveis (ex.: "DiskDude!" gravado por
            // ferramentas antigas): só o nibble baixo do mapper é válido
            mapperNumber = header.flags6 >> 4;
            prg_bytes = header.prgRomChunks * PRG_BANK_SIZE;
            chr_bytes = header.chrRomChunks * CHR_BANK_SIZE;
            break;

        case FileFormat::INES:
            mapperNumber = (header.flags7 & 0xF0) | (header.flags6 >> 4);
            prg_bytes = header.prgRomChunks * PRG_BANK_SIZE;
            chr_bytes = header.chrRomChunks * CHR_BANK_SIZE;
            break;

        case FileFormat::NES20:
            // Mapper de 12 bits: os 4 bits mais altos vêm do byte 8
            mapperNumber = ((header.flags8 & 0x0F) << 8) | (header.flags7 & 0xF0) | (header.flags6 >> 4);
            prg_bytes = nes20RomSize(header.prgRomChunks, header.flags9 & 0x0F, PRG_BANK_SIZE);
            chr_bytes = nes20RomSize(header.chrRomChunks, header.flags9 >> 4,   CHR_BANK_SIZE);
            break;
    }

    // Carregamento das memórias

    loadStatus = Status::Corrupted;
    if (prg_bytes == 0)
        return;     // Todo cartucho precisa de código

    prgMemory.resize(prg_bytes);
    if (!file.read(reinterpret_cast<char*>(prgMemory.data()), prg_bytes))
        return;

    if (chr_bytes == 0)
    {
        // Sem CHR ROM: o cartucho usa 8 KB de CHR RAM, gravável pela PPU
        chrIsRam = true;
        chrMemory.assign(CHR_BANK_SIZE, 0x00);
    }
    else
    {
        chrMemory.resize(chr_bytes);
        if (!file.read(reinterpret_cast<char*>(chrMemory.data()), chr_bytes))
            return;
    }

    // Escolha do mapper a partir do número descoberto no cabeçalho
    switch (mapperNumber)
    {
        case 0:
            mapper = std::make_unique<Mapper000>(prgMemory.size(), chrMemory.size(), chrIsRam);
            break;

        default:
            loadStatus = Status::UnsupportedMapper;
            return;
    }

    loadStatus = Status::Ok;
}

CartridgePort::~CartridgePort()
{

}

// Comunicação com os barramentos

bool CartridgePort::cpuRead(uint16_t addr, uint8_t& data) const
{
    uint32_t mapped = 0;
    if (mapper && mapper->cpuMapRead(addr, mapped))
    {
        data = prgMemory[mapped];
        return true;
    }
    return false;
}

bool CartridgePort::cpuWrite(uint16_t addr, uint8_t data)
{
    uint32_t mapped = 0;
    if (mapper && mapper->cpuMapWrite(addr, mapped))
    {
        prgMemory[mapped] = data;
        return true;
    }
    return false;
}

bool CartridgePort::ppuRead(uint16_t addr, uint8_t& data) const
{
    uint32_t mapped = 0;
    if (mapper && mapper->ppuMapRead(addr, mapped))
    {
        data = chrMemory[mapped];
        return true;
    }
    return false;
}

bool CartridgePort::ppuWrite(uint16_t addr, uint8_t data)
{
    uint32_t mapped = 0;
    if (mapper && mapper->ppuMapWrite(addr, mapped))
    {
        chrMemory[mapped] = data;
        return true;
    }
    return false;
}

CartridgePort::FileFormat CartridgePort::detectFormat(const Header& header)
{
    uint8_t identifier = (header.flags7 >> 2) & 0x03;

    switch (identifier)
    {
        case 0x02:
            return FileFormat::NES20;

        case 0x00:
        {
            const uint8_t* tail = &header.unused[1];   // Bytes 12..15
            bool tail_is_clean = tail[0] == 0 && tail[1] == 0 && tail[2] == 0 && tail[3] == 0;
            return tail_is_clean ? FileFormat::INES : FileFormat::ArchaicINES;
        }

        default:
            return FileFormat::ArchaicINES;
    }
}

size_t CartridgePort::nes20RomSize(uint8_t lsb, uint8_t msbNibble, size_t unit)
{
    if (msbNibble == 0x0F)
    {
        uint8_t exponent   = lsb >> 2;
        uint8_t multiplier = lsb & 0x03;
        if (exponent >= 8 * sizeof(size_t) - 3)
            return 0;   // Tamanho absurdo: trata como arquivo inválido
        return (size_t(1) << exponent) * (multiplier * 2 + 1);
    }

    return ((size_t(msbNibble) << 8) | lsb) * unit;
}
