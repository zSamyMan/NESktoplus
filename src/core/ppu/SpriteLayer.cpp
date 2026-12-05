#include "core/ppu/SpriteLayer.h"
#include "core/ppu/PpuMemory.h"

void SpriteLayer::reset()
{
    count = 0;
}

// Linha do sprite = linha atual - Y (o evaluator garante que está no intervalo)
void SpriteLayer::fetch(uint8_t slot, const SpriteEvaluator& evaluator, int16_t scanline,
                        uint8_t height, uint16_t patternBase8x8)
{
    if (slot == 0)
        count = evaluator.count();
    if (slot >= count)
        return;

    SpriteEntry entry   = evaluator.sprite(slot);
    uint16_t    address = patternAddress(entry, uint8_t(scanline - entry.y), height, patternBase8x8);

    LineSprite& sprite  = sprites[slot];
    sprite.entry        = entry;
    sprite.isSpriteZero = (slot == 0) && evaluator.spriteZeroIncluded();
    sprite.patternLow   = memory.ppuRead(address);
    sprite.patternHigh  = memory.ppuRead(address + 8);

    if (entry.flipHorizontal())
    {
        sprite.patternLow  = reverseBits(sprite.patternLow);
        sprite.patternHigh = reverseBits(sprite.patternHigh);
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
