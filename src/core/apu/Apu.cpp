#include "core/apu/Apu.h"

Apu::Apu()
    : channels{ &pulse1, &pulse2, &triangle, &noise, &dmc }
{
}

void Apu::reset()
{
    cpuWrite(0x4015, 0x00);
    frameCounter.reset();
}

void Apu::clock()
{
    for (Channel* channel : channels)
        channel->clockTimer();

    applyFrameEvents(frameCounter.clock());
    output.addInput(mix());
}

// $4000-$4013: 4 registradores por canal; $4015: habilita canais; $4017: frame counter
void Apu::cpuWrite(uint16_t addr, uint8_t data)
{
    if (addr <= 0x4013)
    {
        uint8_t index = (addr - 0x4000) / 4;
        if (index < CHANNEL_COUNT)
            channels[index]->writeRegister(addr & 0x03, data);
    }
    else if (addr == 0x4015)
    {
        for (uint8_t i = 0; i < CHANNEL_COUNT; i++)
            channels[i]->setEnabled(data & (1 << i));
    }
    else if (addr == 0x4017)
    {
        applyFrameEvents(frameCounter.write(data));
    }
}

// $4015: bit i = canal i ativo, bit 6 = IRQ do frame counter (a leitura a limpa),
// bit 7 = IRQ do DMC
uint8_t Apu::cpuRead(uint16_t addr, bool bReadOnly)
{
    if (addr != 0x4015)
        return 0x00;

    uint8_t status = 0x00;
    for (uint8_t i = 0; i < CHANNEL_COUNT; i++)
        if (channels[i]->active()) status |= (1 << i);

    if (frameCounter.irqFlag())
    {
        status |= 0x40;
        if (!bReadOnly) frameCounter.clearIrq();
    }
    if (dmc.irqFlag())
        status |= 0x80;
    return status;
}

void Apu::applyFrameEvents(uint8_t events)
{
    for (Channel* channel : channels)
    {
        if (events & FrameCounter::QUARTER_FRAME) channel->clockQuarterFrame();
        if (events & FrameCounter::HALF_FRAME)    channel->clockHalfFrame();
    }
}

// Mixer não linear do hardware (aproximação da nesdev), saída 0..~1
float Apu::mix() const
{
    float pulses = channels[PULSE_1]->output() + channels[PULSE_2]->output();
    float pulseOut = pulses == 0.0f ? 0.0f : 95.88f / (8128.0f / pulses + 100.0f);

    float tnd = channels[TRIANGLE]->output() / 8227.0f
              + channels[NOISE]->output()    / 12241.0f
              + channels[DMC]->output()      / 22638.0f;
    float tndOut = tnd == 0.0f ? 0.0f : 159.79f / (1.0f / tnd + 100.0f);

    return pulseOut + tndOut;
}
