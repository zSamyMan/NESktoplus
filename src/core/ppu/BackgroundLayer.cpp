#include "core/ppu/BackgroundLayer.h"
#include "core/ppu/PpuMemory.h"
#include "core/ppu/VramAddress.h"

void BackgroundLayer::reset()
{
    nextTileId = nextPalette = nextPatternLow = nextPatternHigh = 0x00;
    patternLow.clear();
    patternHigh.clear();
    paletteLow.clear();
    paletteHigh.clear();
}

void BackgroundLayer::fetch(uint8_t phase, const VramAddress& address, uint16_t patternBase)
{
    uint16_t tileRow = patternBase + nextTileId * 16 + address.fineY();

    switch (phase)
    {
        case 0:
            reloadShifters();
            nextTileId = memory.ppuRead(address.tileAddress());
            break;

        case 2:
        {
            // Cada 2 bits do atributo escolhem a paleta de um quadrante 2x2
            uint8_t attribute = memory.ppuRead(address.attributeAddress());
            uint8_t shift = ((address.coarseY() & 0x02) << 1) | (address.coarseX() & 0x02);
            nextPalette = (attribute >> shift) & 0x03;
            break;
        }

        case 4: nextPatternLow  = memory.ppuRead(tileRow);     break;
        case 6: nextPatternHigh = memory.ppuRead(tileRow + 8); break;
    }
}

// A paleta vale para os 8 pixels do tile: é expandida para 8 bits iguais
void BackgroundLayer::reloadShifters()
{
    patternLow.reload(nextPatternLow);
    patternHigh.reload(nextPatternHigh);
    paletteLow.reload((nextPalette & 0x01) ? 0xFF : 0x00);
    paletteHigh.reload((nextPalette & 0x02) ? 0xFF : 0x00);
}

void BackgroundLayer::shift()
{
    patternLow.shift();
    patternHigh.shift();
    paletteLow.shift();
    paletteHigh.shift();
}

LayerPixel BackgroundLayer::output(uint8_t fineX) const
{
    LayerPixel result;
    result.pixel   = (patternHigh.bitAt(fineX) << 1) | patternLow.bitAt(fineX);
    result.palette = (paletteHigh.bitAt(fineX) << 1) | paletteLow.bitAt(fineX);
    return result;
}
