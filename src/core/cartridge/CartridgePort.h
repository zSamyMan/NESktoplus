#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "core/cartridge/Mappers.h"

class Cartridge;

class CartridgePort
{
    public:
        // Formatos de arquivo .nes reconhecidos na fase de descoberta
        enum class FileFormat
        {
            ArchaicINES,  // iNES antigo: bytes 7..15 podem conter lixo
            INES,         // iNES 1.0
            NES20,        // NES 2.0 (extensão compatível do iNES)
        };

        enum class Mirroring
        {
            Horizontal,
            Vertical,
        };

        // Resultado da fase de descoberta
        enum class Status
        {
            Ok,
            FileNotFound,
            NotNesFile,         // Sem a assinatura "NES\x1A"
            Corrupted,          // Arquivo menor que o cabeçalho indica
            UnsupportedMapper,  // Cabeçalho válido, mapper ainda não implementado
        };

        explicit CartridgePort(const std::string& fileName);
        ~CartridgePort();

        void connectCartridge(Cartridge* cartridge) { this->cartridge = cartridge; }

        // Comunicação com os barramentos. Devolvem true se o cartucho
        // responde pelo endereço (quem decide é o mapper).
        bool cpuRead(uint16_t addr, uint8_t& data) const;
        bool cpuWrite(uint16_t addr, uint8_t data);

        bool ppuRead(uint16_t addr, uint8_t& data) const;
        bool ppuWrite(uint16_t addr, uint8_t data);

        // Informações descobertas no arquivo
        bool       isValid() const     { return loadStatus == Status::Ok; }
        Status     status() const      { return loadStatus; }
        FileFormat fileFormat() const  { return format; }
        Mirroring  mirroring() const   { return mirror; }
        uint16_t   mapperId() const    { return mapperNumber; }
        size_t     prgSize() const     { return prgMemory.size(); }
        size_t     chrSize() const     { return chrMemory.size(); }
        bool       usesChrRam() const  { return chrIsRam; }

    private:
        // Cabeçalho de 16 bytes no início de todo arquivo .nes
        struct Header
        {
            char    name[4];        // "NES\x1A"
            uint8_t prgRomChunks;   // Byte 4: PRG ROM em blocos de 16 KB (LSB no NES 2.0)
            uint8_t chrRomChunks;   // Byte 5: CHR ROM em blocos de 8 KB  (LSB no NES 2.0)
            uint8_t flags6;         // Espelhamento, bateria, trainer, nibble baixo do mapper
            uint8_t flags7;         // Nibble alto do mapper e identificação do formato
            uint8_t flags8;         // NES 2.0: bits altos do mapper / submapper
            uint8_t flags9;         // NES 2.0: MSB dos tamanhos de PRG e CHR
            uint8_t flags10;
            uint8_t unused[5];      // Bytes 11..15
        };

        static FileFormat detectFormat(const Header& header);
        static size_t     nes20RomSize(uint8_t lsb, uint8_t msbNibble, size_t unit);

        static constexpr size_t PRG_BANK_SIZE = 16 * 1024;
        static constexpr size_t CHR_BANK_SIZE = 8 * 1024;
        static constexpr size_t TRAINER_SIZE  = 512;

        Cartridge* cartridge = nullptr;

        std::vector<uint8_t> prgMemory;
        std::vector<uint8_t> chrMemory;

        std::unique_ptr<Mapper> mapper;     // Criado na fase de descoberta

        FileFormat format   = FileFormat::INES;
        Mirroring  mirror   = Mirroring::Horizontal;
        uint16_t   mapperNumber = 0;
        bool       chrIsRam = false;
        Status     loadStatus = Status::FileNotFound;
};
