#include "core/ppu/SpriteEvaluator.h"

void SpriteEvaluator::clock(const ObjectAttributeMemory& oam, uint16_t cycle, int16_t scanline, uint8_t height)
{
    if (cycle >= 1 && cycle <= 64)
    {
        if (cycle == 1)
            startLine();
        if (cycle % 2 == 0)
            secondary[cycle / 2 - 1] = 0xFF;
        return;
    }

    // Leitura no ciclo ímpar, escrita no par: um passo a cada 2 ciclos.
    // Não há avaliação na linha de pré-renderização.
    if (cycle >= 65 && cycle <= 256 && cycle % 2 == 0 && scanline >= 0)
        step(oam, scanline, height);
}

SpriteEntry SpriteEvaluator::sprite(uint8_t slot) const
{
    const uint8_t* bytes = &secondary[slot * 4];
    return SpriteEntry{ bytes[0], bytes[1], bytes[2], bytes[3] };
}

void SpriteEvaluator::startLine()
{
    state = State::CopyY;
    n = m = found = 0;
    zeroIncluded = false;
    overflow = false;
}

void SpriteEvaluator::step(const ObjectAttributeMemory& oam, int16_t scanline, uint8_t height)
{
    switch (state)
    {
        case State::CopyY:
        {
            uint8_t y = oam.read(n * 4);
            secondary[found * 4] = y;       // O Y é copiado mesmo fora da linha
            if (inRange(y, scanline, height))
            {
                zeroIncluded |= (n == 0);
                m = 1;
                state = State::CopyRest;
            }
            else
                nextSprite();
            break;
        }

        case State::CopyRest:
            secondary[found * 4 + m] = oam.read(n * 4 + m);
            if (++m == 4)
            {
                m = 0;
                found++;
                nextSprite();
            }
            break;

        case State::OverflowCheck:
            if (inRange(oam.read(n * 4 + m), scanline, height))
            {
                overflow = true;
                state = State::Done;
            }
            else
            {
                m = (m + 1) & 0x03;         // Bug do hardware: deveria ficar em 0
                nextSprite();
            }
            break;

        case State::Done:
            break;
    }
}

void SpriteEvaluator::nextSprite()
{
    n = (n + 1) % ObjectAttributeMemory::SPRITE_COUNT;
    if (n == 0)
        state = State::Done;
    else if (found < MAX_PER_LINE)
        state = State::CopyY;
    else
        state = State::OverflowCheck;
}

// O Y da OAM é o topo menos 1: o sprite aparece nas linhas Y+1 a Y+altura,
// então a linha avaliada (anterior) precisa estar em Y .. Y+altura-1
bool SpriteEvaluator::inRange(uint8_t y, int16_t scanline, uint8_t height)
{
    int16_t row = scanline - y;
    return row >= 0 && row < height;
}
