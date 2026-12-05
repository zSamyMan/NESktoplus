#include "SpriteLayer.h"
#include "PpuMemory.h"

void SpriteLayer::reset()
{
    count = 0;
    overflow = false;
}

// O Y da OAM é o topo menos 1: um sprite em Y aparece nas linhas Y+1 a Y+altura.
// Avaliar na linha "scanline" para a linha seguinte dá a linha do sprite = scanline - Y.
void SpriteLayer::prepareNextLine(const ObjectAttributeMemory& oam, int16_t scanline,
                                  uint8_t height, uint16_t patternBase8x8)
{
    count = 0;
    overflow = false;

    for (uint8_t i = 0; i < ObjectAttributeMemory::SPRITE_COUNT; i++)
    {
        SpriteEntry entry = oam.sprite(i);
        int16_t row = scanline - entry.y;
        if (row < 0 || row >= height)
            continue;

        if (count == MAX_PER_LINE)
        {
            overflow = true;
            break;
        }

        uint16_t address = patternAddress(entry, row, height, patternBase8x8);

        LineSprite& sprite  = sprites[count++];
        sprite.entry        = entry;
        sprite.isSpriteZero = (i == 0);
        sprite.patternLow   = memory.ppuRead(address);
        sprite.patternHigh  = memory.ppuRead(address + 8);

        if (entry.flipHorizontal())
        {
            sprite.patternLow  = reverseBits(sprite.patternLow);
            sprite.patternHigh = reverseBits(sprite.patternHigh);
        }
    }
}

// Sprites anteriores na OAM têm prioridade: vence o primeiro pixel opaco
SpritePixel SpriteLayer::output(uint16_t x) const
{
    SpritePixel result;

    for (uint8_t i = 0; i < count; i++)
    {
        const LineSprite& sprite = sprites[i];
        int16_t column = x - sprite.entry.x;
        if (column < 0 || column > 7)
            continue;

        uint8_t bit   = 7 - column;
        uint8_t pixel = (((sprite.patternHigh >> bit) & 0x01) << 1) | ((sprite.patternLow >> bit) & 0x01);
        if (pixel == 0)
            continue;

        result.pixel            = pixel;
        result.palette          = 4 + sprite.entry.palette();
        result.behindBackground = sprite.entry.behindBackground();
        result.isSpriteZero     = sprite.isSpriteZero;
        break;
    }

    return result;
}

// 8x8: tabela definida por PPUCTRL.
// 8x16: o bit 0 do tile escolhe a tabela; a metade de baixo usa o tile seguinte.
uint16_t SpriteLayer::patternAddress(const SpriteEntry& sprite, uint8_t row,
                                     uint8_t height, uint16_t patternBase8x8) const
{
    if (sprite.flipVertical())
        row = height - 1 - row;

    if (height == 8)
        return patternBase8x8 + sprite.tileId * 16 + row;

    uint16_t table = (sprite.tileId & 0x01) ? 0x1000 : 0x0000;
    uint8_t  tile  = (sprite.tileId & 0xFE) + (row >= 8 ? 1 : 0);
    return table + tile * 16 + (row & 0x07);
}

uint8_t SpriteLayer::reverseBits(uint8_t value)
{
    uint8_t result = 0;
    for (int i = 0; i < 8; i++)
        result |= ((value >> i) & 0x01) << (7 - i);
    return result;
}
