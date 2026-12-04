#include "R2C02.h"
#include "CartridgePort.h"

#include <cstring>

R2C02::R2C02()
{
    std::memset(tblName, 0x00, sizeof(tblName));
    std::memset(tblPalette, 0x00, sizeof(tblPalette));
}

R2C02::~R2C02()
{

}

void R2C02::connectCartridge(const std::shared_ptr<CartridgePort>& cartridge)
{
    this->cart = cartridge;
}

// ---------------------------------------------------------------------------
// Barramento da CPU: os 8 registradores da PPU, espelhados em $2000-$3FFF.
// O Bus já entrega o endereço reduzido a 0..7.
// ---------------------------------------------------------------------------

uint8_t R2C02::cpuRead(uint16_t addr, bool /* bReadOnly */) const
{
    uint8_t data = 0x00;

    switch (addr)
    {
        case 0x0000: break; // Control  (PPUCTRL)   - somente escrita
        case 0x0001: break; // Mask     (PPUMASK)   - somente escrita
        case 0x0002: break; // Status   (PPUSTATUS)
        case 0x0003: break; // OAM Address          - somente escrita
        case 0x0004: break; // OAM Data
        case 0x0005: break; // Scroll   (PPUSCROLL) - somente escrita
        case 0x0006: break; // Address  (PPUADDR)   - somente escrita
        case 0x0007: break; // Data     (PPUDATA)
    }

    return data;
}

void R2C02::cpuWrite(uint16_t addr, uint8_t /* data */)
{
    switch (addr)
    {
        case 0x0000: break; // Control
        case 0x0001: break; // Mask
        case 0x0002: break; // Status (somente leitura)
        case 0x0003: break; // OAM Address
        case 0x0004: break; // OAM Data
        case 0x0005: break; // Scroll
        case 0x0006: break; // Address
        case 0x0007: break; // Data
    }
}

// ---------------------------------------------------------------------------
// Barramento da PPU (14 bits):
//   $0000-$1FFF  pattern tables -> cartucho (CHR)
//   $2000-$3EFF  nametables     -> 2 KB internos, espelhados conforme o cartucho
//   $3F00-$3FFF  paleta         -> 32 bytes internos, espelhados
// ---------------------------------------------------------------------------

uint8_t R2C02::ppuRead(uint16_t addr, bool /* bReadOnly */) const
{
    uint8_t data = 0x00;
    addr &= 0x3FFF;

    if (cart && cart->ppuRead(addr, data))
    {
        // O cartucho respondeu (pattern tables)
    }
    else if (addr >= 0x2000 && addr <= 0x3EFF)
    {
        data = tblName[nameTableIndex(addr)][addr & 0x03FF];
    }
    else if (addr >= 0x3F00)
    {
        data = tblPalette[paletteIndex(addr)];
    }

    return data;
}

void R2C02::ppuWrite(uint16_t addr, uint8_t data)
{
    addr &= 0x3FFF;

    if (cart && cart->ppuWrite(addr, data))
    {
        // O cartucho aceitou a escrita (CHR RAM)
    }
    else if (addr >= 0x2000 && addr <= 0x3EFF)
    {
        tblName[nameTableIndex(addr)][addr & 0x03FF] = data;
    }
    else if (addr >= 0x3F00)
    {
        tblPalette[paletteIndex(addr)] = data;
    }
}

// O espaço de nametables tem 4 KB lógicos, mas só 2 KB físicos.
// O cartucho define como os 4 quadrantes de 1 KB são espelhados:
//   Vertical:   [0][1]      Horizontal: [0][0]
//               [0][1]                  [1][1]
uint8_t R2C02::nameTableIndex(uint16_t addr) const
{
    uint16_t offset = addr & 0x0FFF;   // $3000-$3EFF espelha $2000-$2EFF

    bool vertical = cart && cart->mirroring() == CartridgePort::Mirroring::Vertical;

    return vertical ? (offset >> 10) & 0x01 : (offset >> 11) & 0x01;
}

// 32 bytes espelhados em $3F00-$3FFF. As entradas $3F10/$14/$18/$1C são
// espelhos de $3F00/$04/$08/$0C (cor de fundo compartilhada).
uint16_t R2C02::paletteIndex(uint16_t addr) const
{
    uint16_t index = addr & 0x001F;
    if ((index & 0x13) == 0x10)
        index &= 0x0F;
    return index;
}
