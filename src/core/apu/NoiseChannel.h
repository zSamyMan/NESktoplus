#pragma once
#include "core/apu/Channel.h"
#include "core/apu/Envelope.h"
#include "core/apu/LengthCounter.h"
#include "core/apu/Timer.h"

// Ruído pseudoaleatório (LFSR de 15 bits), usado na percussão
class NoiseChannel : public Channel
{
    private: // Acesso apenas pelo contrato Channel
        void writeRegister(uint8_t reg, uint8_t data) override;
        void setEnabled(bool enabled) override { length.setEnabled(enabled); }
        bool active() const override           { return length.active(); }

        void clockTimer() override;
        void clockQuarterFrame() override { envelope.clock(); }
        void clockHalfFrame() override    { length.clock(); }

        uint8_t output() const override;

    private:
        static const uint16_t PERIODS[16];      // Em ciclos da CPU (NTSC)

        Envelope      envelope;
        LengthCounter length;
        Timer         timer;

        uint16_t shiftRegister = 0x0001;
        bool     shortMode     = false;         // Sequência de 93 passos (som metálico)
};
