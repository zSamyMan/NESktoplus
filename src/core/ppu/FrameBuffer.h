#pragma once
#include <cstdint>
#include <vector>

// Cor como sai da PPU: bits 0-5 = índice na paleta do NES (0-63),
// bits 6-8 = ênfase de vermelho, verde e azul (PPUMASK bits 5-7)
using NesColour = uint16_t;

// Imagem em cores do NES, independente de biblioteca gráfica.
// Os frontends convertem para RGB com a NesPalette.
class FrameBuffer
{
    public:
        FrameBuffer(uint16_t width, uint16_t height)
            : w(width), h(height), pixels(size_t(width) * height, 0) {}

        uint16_t width() const  { return w; }
        uint16_t height() const { return h; }

        NesColour at(uint16_t x, uint16_t y) const      { return pixels[size_t(y) * w + x]; }
        void      set(uint16_t x, uint16_t y, NesColour c) { pixels[size_t(y) * w + x] = c; }

        const NesColour* data() const { return pixels.data(); }

    private:
        uint16_t w;
        uint16_t h;
        std::vector<NesColour> pixels;
};
