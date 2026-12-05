#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "core/apu/AudioBuffer.h"
#include "core/apu/Channel.h"
#include "core/apu/FrameCounter.h"
#include "core/apu/PulseChannel.h"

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

        bool irq() const { return frameCounter.irqFlag(); }        // Linha de IRQ (nível)

        AudioBuffer&       audio()       { return output; }
        const AudioBuffer& audio() const { return output; }

    private:
        void  applyFrameEvents(uint8_t events);
        float mix() const;

        enum ChannelIndex : uint8_t { PULSE_1, PULSE_2, CHANNEL_COUNT };

        PulseChannel pulse1{Sweep::Negate::OnesComplement};
        PulseChannel pulse2{Sweep::Negate::TwosComplement};
        std::array<Channel*, CHANNEL_COUNT> channels;   // Acesso polimórfico, na ordem dos registradores

        FrameCounter frameCounter;
        AudioBuffer  output;
};
