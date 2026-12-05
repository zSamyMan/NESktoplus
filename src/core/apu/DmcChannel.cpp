#include "core/apu/DmcChannel.h"

const uint16_t DmcChannel::RATES[16] =
{
    428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54,
};

// Registradores: 0 = IL-- RRRR, 1 = -DDD DDDD, 2 = endereço, 3 = tamanho
void DmcChannel::writeRegister(uint8_t reg, uint8_t data)
{
    switch (reg & 0x03)
    {
        case 0:
            irqEnabled = data & 0x80;
            loop       = data & 0x40;
            timer.setPeriod(RATES[data & 0x0F] - 1);
            if (!irqEnabled) irq = false;
            break;
        case 1:
            level = data & 0x7F;
            break;
        case 2:
            startAddress = 0xC000 + data * 64;
            break;
        case 3:
            sampleLength = data * 16 + 1;
            break;
    }
}

void DmcChannel::setEnabled(bool enabled)
{
    irq = false;
    if (!enabled)
        bytesRemaining = 0;
    else if (bytesRemaining == 0)
        restart();
}

void DmcChannel::restart()
{
    currentAddress = startAddress;
    bytesRemaining = sampleLength;
}

// Ao fim da amostra: recomeça (loop) ou pede IRQ
void DmcChannel::loadSample(uint8_t data)
{
    buffer      = data;
    bufferEmpty = false;
    currentAddress = (currentAddress == 0xFFFF) ? 0x8000 : currentAddress + 1;

    if (--bytesRemaining == 0)
    {
        if (loop)            restart();
        else if (irqEnabled) irq = true;
    }
}

void DmcChannel::clockTimer()
{
    if (timer.clock())
        clockOutput();
}

// Cada bit sobe ou desce o nível em 2, sem sair de 0..127
void DmcChannel::clockOutput()
{
    if (!silence)
    {
        if (shifter & 0x01) { if (level <= 125) level += 2; }
        else                { if (level >= 2)   level -= 2; }
        shifter >>= 1;
    }

    if (--bitsRemaining == 0)
    {
        bitsRemaining = 8;
        silence = bufferEmpty;
        if (!bufferEmpty)
        {
            shifter     = buffer;
            bufferEmpty = true;
        }
    }
}
