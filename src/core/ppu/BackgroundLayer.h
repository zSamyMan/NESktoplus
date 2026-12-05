#pragma once
#include <cstdint>

#include "core/ppu/LayerPixel.h"
#include "core/ppu/ShiftRegister.h"

class PpuMemory;
class VramAddress;

// Camada de background: busca um tile a cada 8 ciclos e entrega um pixel
// por ciclo através de registradores de deslocamento.
class BackgroundLayer
{
    public:
        explicit BackgroundLayer(const PpuMemory& memory) : memory(memory) {}

        void reset();

        // Etapa da busca (phase = 0-7 dentro do ciclo de 8) para o tile em "address"
        void fetch(uint8_t phase, const VramAddress& address, uint16_t patternBase);

        void reloadShifters();
        void shift();

        LayerPixel output(uint8_t fineX) const;

    private:
        const PpuMemory& memory;

        // Próximo tile, já buscado e aguardando a recarga dos registradores
        uint8_t nextTileId      = 0x00;
        uint8_t nextPalette     = 0x00;
        uint8_t nextPatternLow  = 0x00;
        uint8_t nextPatternHigh = 0x00;

        ShiftRegister patternLow;
        ShiftRegister patternHigh;
        ShiftRegister paletteLow;
        ShiftRegister paletteHigh;
};
