#include "core/ppu/NesPalette.h"

namespace
{
    // RGB aproximado dos 64 índices do 2C02
    const uint8_t BASE[64][3] =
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
}

// Cada bit de ênfase escurece os canais que NÃO enfatiza.
// As colunas $xE/$xF (pretos) não são afetadas.
NesPalette::NesPalette()
{
    for (uint16_t colour = 0; colour < COLOUR_COUNT; colour++)
    {
        const uint8_t* base     = BASE[colour & 0x3F];
        const uint8_t  emphasis = colour >> 6;              // bit 0 R, bit 1 G, bit 2 B
        const bool     isBlack  = (colour & 0x0E) == 0x0E;

        uint8_t rgb[3];
        for (int channel = 0; channel < 3; channel++)
        {
            float value = base[channel];
            if (!isBlack)
                for (int bit = 0; bit < 3; bit++)
                    if ((emphasis >> bit & 1) && bit != channel)
                        value *= ATTENUATION;
            rgb[channel] = uint8_t(value + 0.5f);
        }
        table[colour] = { rgb[0], rgb[1], rgb[2] };
    }
}
