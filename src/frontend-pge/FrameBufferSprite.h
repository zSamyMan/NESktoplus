#pragma once
#include "core/ppu/FrameBuffer.h"
#include "core/ppu/NesPalette.h"
#include "olc/olcPixelGameEngine.h"

// Adaptador: converte a imagem do núcleo (cores do NES) em um sprite do PGE
class FrameBufferSprite
{
    public:
        FrameBufferSprite(uint16_t width, uint16_t height) : sprite(width, height) {}

        static olc::Pixel toPixel(const NesPalette& palette, NesColour colour)
        {
            Rgb c = palette.rgb(colour);
            return olc::Pixel(c.r, c.g, c.b);
        }

        olc::Sprite* update(const FrameBuffer& frame, const NesPalette& palette)
        {
            for (uint16_t y = 0; y < frame.height(); y++)
                for (uint16_t x = 0; x < frame.width(); x++)
                    sprite.SetPixel(x, y, toPixel(palette, frame.at(x, y)));
            return &sprite;
        }

    private:
        olc::Sprite sprite;
};
