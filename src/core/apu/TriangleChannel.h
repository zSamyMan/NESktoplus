#pragma once
#include "core/apu/Channel.h"
#include "core/apu/LengthCounter.h"
#include "core/apu/Timer.h"

// Onda triangular de 32 passos, sem controle de volume (usada no baixo)
class TriangleChannel : public Channel
{
    private: // Acesso apenas pelo contrato Channel
        void writeRegister(uint8_t reg, uint8_t data) override;
        void setEnabled(bool enabled) override { length.setEnabled(enabled); }
        bool active() const override           { return length.active(); }

        void clockTimer() override;
        void clockQuarterFrame() override;      // Contador linear
        void clockHalfFrame() override { length.clock(); }

        uint8_t output() const override;

    private:
        LengthCounter length;
        Timer         timer;

        uint8_t step          = 0;
        bool    control       = false;  // Também é o halt da duração
        uint8_t linearReload  = 0;
        uint8_t linearCounter = 0;
        bool    linearReloadFlag = false;
};
