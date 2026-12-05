#pragma once
#include "core/apu/Channel.h"
#include "core/apu/Envelope.h"
#include "core/apu/LengthCounter.h"
#include "core/apu/Sweep.h"
#include "core/apu/Timer.h"

// Onda quadrada com ciclo de trabalho de 12,5%, 25%, 50% ou 75%
class PulseChannel : public Channel
{
    public:
        explicit PulseChannel(Sweep::Negate negate) : sweep(negate) {}

    private: // Acesso apenas pelo contrato Channel
        void writeRegister(uint8_t reg, uint8_t data) override;
        void setEnabled(bool enabled) override { length.setEnabled(enabled); }
        bool active() const override           { return length.active(); }

        void clockTimer() override;
        void clockQuarterFrame() override;
        void clockHalfFrame() override;

        uint8_t output() const override;

    private:
        static const uint8_t DUTY[4][8];

        Envelope      envelope;
        LengthCounter length;
        Sweep         sweep;
        Timer         timer;

        uint8_t duty     = 0;
        uint8_t step     = 0;
        bool    oddCycle = false;   // O timer dos pulsos anda a cada 2 ciclos da CPU
};
