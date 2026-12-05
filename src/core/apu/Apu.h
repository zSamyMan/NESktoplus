#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "core/apu/AudioBuffer.h"
#include "core/apu/Channel.h"
#include "core/apu/FrameCounter.h"
#include "core/apu/PulseChannel.h"
#include "core/apu/TriangleChannel.h"
#include "core/apu/NoiseChannel.h"
#include "core/apu/DmcChannel.h"

// APU do 2A03: canais de som, frame counter e mixer.
// Ligada ao Bus pelos registradores $4000-$4013, $4015 e $4017.
class Apu
{
    public:
        Apu();

        void reset();
        void clock();                                   // Um ciclo da CPU

        void    cpuWrite(uint16_t addr, uint8_t data);
        uint8_t cpuRead(uint16_t addr, bool bReadOnly = false);    // $4015

        bool irq() const { return frameCounter.irqFlag() || dmc.irqFlag(); }   // Linha de IRQ (nível)

        // DMC: o Bus lê o byte pedido e o entrega, segurando a CPU
        bool     dmcNeedsSample() const    { return dmc.needsSample(); }
        uint16_t dmcSampleAddress() const  { return dmc.sampleAddress(); }
        void     dmcLoadSample(uint8_t data) { dmc.loadSample(data); }

        AudioBuffer&       audio()       { return output; }
        const AudioBuffer& audio() const { return output; }

    private:
        void  applyFrameEvents(uint8_t events);
        float mix() const;

        enum ChannelIndex : uint8_t { PULSE_1, PULSE_2, TRIANGLE, NOISE, DMC, CHANNEL_COUNT };

        PulseChannel pulse1{Sweep::Negate::OnesComplement};
        PulseChannel pulse2{Sweep::Negate::TwosComplement};
        TriangleChannel triangle;
        NoiseChannel    noise;
        DmcChannel      dmc;
        std::array<Channel*, CHANNEL_COUNT> channels;   // Acesso polimórfico, na ordem dos registradores

        FrameCounter frameCounter;
        AudioBuffer  output;
};
