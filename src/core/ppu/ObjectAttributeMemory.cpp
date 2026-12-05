#include "core/ppu/ObjectAttributeMemory.h"

// Os bits 2-4 do byte de atributo não existem no hardware
void ObjectAttributeMemory::write(uint8_t addr, uint8_t data)
{
    if ((addr & 0x03) == 2)
        data &= 0xE3;
    bytes[addr] = data;
}

SpriteEntry ObjectAttributeMemory::sprite(uint8_t index) const
{
    uint8_t base = (index % SPRITE_COUNT) * 4;

    SpriteEntry entry;
    entry.y         = bytes[base + 0];
    entry.tileId    = bytes[base + 1];
    entry.attribute = bytes[base + 2];
    entry.x         = bytes[base + 3];
    return entry;
}
