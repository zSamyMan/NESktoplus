#include "R2C02.h"
#include "CartridgePort.h"

#include <cstring>

R2C02::R2C02()
{
    std::memset(tblName, 0x00, sizeof(tblName));
    std::memset(tblPalette, 0x00, sizeof(tblPalette));

    // Paleta de cores do 2C02 (RGB aproximado de cada um dos 64 índices)
    static const uint8_t rgb[0x40][3] =
    {
        { 84, 84, 84}, {  0, 30,116}, {  8, 16,144}, { 48,  0,136}, { 68,  0,100}, { 92,  0, 48}, { 84,  4,  0}, { 60, 24,  0},
        { 32, 42,  0}, {  8, 58,  0}, {  0, 64,  0}, {  0, 60,  0}, {  0, 50, 60}, {  0,  0,  0}, {  0,  0,  0}, {  0,  0,  0},
        {152,150,152}, {  8, 76,196}, { 48, 50,236}, { 92, 30,228}, {136, 20,176}, {160, 20,100}, {152, 34, 32}, {120, 60,  0},
        { 84, 90,  0}, { 40,114,  0}, {  8,124,  0}, {  0,118, 40}, {  0,102,120}, {  0,  0,  0}, {  0,  0,  0}, {  0,  0,  0},
        {236,238,236}, { 76,154,236}, {120,124,236}, {176, 98,236}, {228, 84,236}, {236, 88,180}, {236,106,100}, {212,136, 32},
        {160,170,  0}, {116,196,  0}, { 76,208, 32}, { 56,204,108}, { 56,180,204}, { 60, 60, 60}, {  0,  0,  0}, {  0,  0,  0},
        {236,238,236}, {168,204,236}, {188,188,236}, {212,178,236}, {236,174,236}, {236,174,212}, {236,180,176}, {228,196,144},
        {204,210,120}, {180,222,120}, {168,226,144}, {152,226,180}, {160,214,228}, {160,162,160}, {  0,  0,  0}, {  0,  0,  0},
    };
    for (int i = 0; i < 0x40; i++)
        palScreen[i] = olc::Pixel(rgb[i][0], rgb[i][1], rgb[i][2]);
}

R2C02::~R2C02()
{

}

void R2C02::connectCartridge(const std::shared_ptr<CartridgePort>& cartridge)
{
    this->cart = cartridge;
}

void R2C02::reset()
{
    control = mask = status = 0x00;
    vram_addr = 0x0000;
    address_latch = false;
    data_buffer = 0x00;
    scroll_x = scroll_y = 0x00;
    nmi = false;
    scanline = 0;
    cycle = 0;
    frame_complete = false;
}

// ---------------------------------------------------------------------------
// Temporização: 341 ciclos por scanline, 262 scanlines por quadro
//   -1        pré-render (limpa o vblank)
//   0..239    linhas visíveis
//   240       pós-render
//   241..260  vblank (a CPU pode acessar a VRAM livremente)
// ---------------------------------------------------------------------------

void R2C02::clock()
{
    if (scanline == 241 && cycle == 1)
    {
        // O quadro terminou: desenha o background e entra em vblank.
        // (Simplificação: o desenho é feito de uma vez, não pixel a pixel.)
        if (mask & MASK_SHOW_BG)
            renderNameTable(0x2000 + (control & CTRL_NAMETABLE) * 0x0400, sprScreen);
        else
            for (int y = 0; y < sprScreen.height; y++)
                for (int x = 0; x < sprScreen.width; x++)
                    sprScreen.SetPixel(x, y, getColourFromPaletteRam(0, 0));

        status |= STATUS_VBLANK;
        if (control & CTRL_NMI_ENABLE)
            nmi = true;
    }

    if (scanline == -1 && cycle == 1)
        status &= ~(STATUS_VBLANK | STATUS_SPRITE_ZERO_HIT | STATUS_SPRITE_OVERFLOW);

    cycle++;
    if (cycle >= 341)
    {
        cycle = 0;
        scanline++;
        if (scanline >= 261)
        {
            scanline = -1;
            frame_complete = true;
        }
    }
}

bool R2C02::pollNmi()
{
    bool requested = nmi;
    nmi = false;
    return requested;
}

// ---------------------------------------------------------------------------
// Barramento da CPU: os 8 registradores da PPU, espelhados em $2000-$3FFF.
// O Bus já entrega o endereço reduzido a 0..7.
// Com bReadOnly (disassembler, depuração) a leitura não altera o estado.
// ---------------------------------------------------------------------------

uint8_t R2C02::cpuRead(uint16_t addr, bool bReadOnly)
{
    uint8_t data = 0x00;

    switch (addr)
    {
        case 0x0000: break; // Control  (PPUCTRL)   - somente escrita
        case 0x0001: break; // Mask     (PPUMASK)   - somente escrita

        case 0x0002:        // Status   (PPUSTATUS)
            // Os 5 bits baixos não existem: devolvem o que estava no barramento
            data = (status & 0xE0) | (data_buffer & 0x1F);
            if (!bReadOnly)
            {
                status &= ~STATUS_VBLANK;
                address_latch = false;
            }
            break;

        case 0x0003: break; // OAM Address          - somente escrita
        case 0x0004: break; // OAM Data             - sprites ainda não implementados
        case 0x0005: break; // Scroll   (PPUSCROLL) - somente escrita
        case 0x0006: break; // Address  (PPUADDR)   - somente escrita

        case 0x0007:        // Data     (PPUDATA)
            if (bReadOnly)
                return data_buffer;

            // A leitura devolve o valor buscado no acesso anterior...
            data = data_buffer;
            data_buffer = ppuRead(vram_addr);
            // ...exceto na paleta, que responde imediatamente
            if (vram_addr >= 0x3F00)
                data = data_buffer;

            vram_addr += (control & CTRL_INCREMENT_32) ? 32 : 1;
            break;
    }

    return data;
}

void R2C02::cpuWrite(uint16_t addr, uint8_t data)
{
    switch (addr)
    {
        case 0x0000: control = data; break; // Control
        case 0x0001: mask    = data; break; // Mask
        case 0x0002: break;                 // Status (somente leitura)
        case 0x0003: break;                 // OAM Address - sprites ainda não implementados
        case 0x0004: break;                 // OAM Data

        case 0x0005:                        // Scroll: X na 1ª escrita, Y na 2ª
            if (!address_latch) scroll_x = data;
            else                scroll_y = data;
            address_latch = !address_latch;
            break;

        case 0x0006:                        // Address: byte alto na 1ª escrita, baixo na 2ª
            if (!address_latch)
                vram_addr = (vram_addr & 0x00FF) | (uint16_t(data & 0x3F) << 8);
            else
                vram_addr = (vram_addr & 0xFF00) | data;
            address_latch = !address_latch;
            break;

        case 0x0007:                        // Data
            ppuWrite(vram_addr, data);
            vram_addr += (control & CTRL_INCREMENT_32) ? 32 : 1;
            break;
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

// ---------------------------------------------------------------------------
// Geração de imagens
// ---------------------------------------------------------------------------

// Cor final de um pixel: índice (0..3) dentro de uma das 8 paletas
olc::Pixel R2C02::getColourFromPaletteRam(uint8_t palette, uint8_t pixel) const
{
    return palScreen[ppuRead(0x3F00 + (palette << 2) + pixel) & 0x3F];
}

// Cada tile tem 8x8 pixels de 2 bits, guardados em dois planos de 8 bytes:
// o plano baixo dá o bit 0 e o plano alto (8 bytes depois) dá o bit 1
const olc::Sprite& R2C02::getPatternTable(uint8_t i, uint8_t palette)
{
    for (uint16_t tileY = 0; tileY < 16; tileY++)
        for (uint16_t tileX = 0; tileX < 16; tileX++)
        {
            uint16_t offset = i * 0x1000 + (tileY * 16 + tileX) * 16;
            for (uint16_t row = 0; row < 8; row++)
            {
                uint8_t low  = ppuRead(offset + row);
                uint8_t high = ppuRead(offset + row + 8);
                for (uint16_t col = 0; col < 8; col++)
                {
                    uint8_t pixel = (((high >> (7 - col)) & 0x01) << 1) | ((low >> (7 - col)) & 0x01);
                    sprPatternTable[i].SetPixel(tileX * 8 + col, tileY * 8 + row,
                                                getColourFromPaletteRam(palette, pixel));
                }
            }
        }

    return sprPatternTable[i];
}

const olc::Sprite& R2C02::getNameTable(uint8_t i)
{
    // Endereço lógico que cai na tabela física i, conforme o espelhamento
    bool vertical = cart && cart->mirroring() == CartridgePort::Mirroring::Vertical;
    uint16_t base = 0x2000 + i * (vertical ? 0x0400 : 0x0800);

    renderNameTable(base, sprNameTable[i]);
    return sprNameTable[i];
}

// Uma nametable tem 32x30 tiles (960 bytes) seguidos de 64 bytes de atributos.
// Cada byte de atributo escolhe a paleta de 4 blocos de 2x2 tiles.
void R2C02::renderNameTable(uint16_t baseAddress, olc::Sprite& target) const
{
    uint16_t pattern_base = (control & CTRL_BG_PATTERN) ? 0x1000 : 0x0000;

    for (uint16_t tileY = 0; tileY < 30; tileY++)
        for (uint16_t tileX = 0; tileX < 32; tileX++)
        {
            uint8_t tile      = ppuRead(baseAddress + tileY * 32 + tileX);
            uint8_t attribute = ppuRead(baseAddress + 0x03C0 + (tileY / 4) * 8 + (tileX / 4));
            uint8_t shift     = ((tileY & 0x02) << 1) | (tileX & 0x02);
            uint8_t palette   = (attribute >> shift) & 0x03;

            for (uint16_t row = 0; row < 8; row++)
            {
                uint8_t low  = ppuRead(pattern_base + tile * 16 + row);
                uint8_t high = ppuRead(pattern_base + tile * 16 + row + 8);
                for (uint16_t col = 0; col < 8; col++)
                {
                    uint8_t pixel = (((high >> (7 - col)) & 0x01) << 1) | ((low >> (7 - col)) & 0x01);
                    // O pixel 0 de qualquer paleta é a cor de fundo ($3F00)
                    target.SetPixel(tileX * 8 + col, tileY * 8 + row,
                                    getColourFromPaletteRam(pixel ? palette : 0, pixel));
                }
            }
        }
}
