#pragma once
#include <cstdint>

#include "core/apu/Channel.h"
#include "core/apu/Timer.h"

// Delta modulation: toca amostras de 1 bit lidas da memória ($C000-$FFFF).
// O canal não acessa o barramento: pede o byte (needsSample) e o Bus o entrega
// (loadSample), roubando ciclos da CPU, como no hardware.
class DmcChannel : public Channel
{
    public: // Leitura de memória, mediada pelo Bus
        bool     needsSample() const   { return bufferEmpty && bytesRemaining > 0; }
        uint16_t sampleAddress() const { return currentAddress; }
        void     loadSample(uint8_t data);

        bool irqFlag() const { return irq; }

    private: // Acesso apenas pelo contrato Channel
        void writeRegister(uint8_t reg, uint8_t data) override;
        void setEnabled(bool enabled) override;         // Também limpa a IRQ
        bool active() const override { return bytesRemaining > 0; }

        void clockTimer() override;
        void clockQuarterFrame() override {}
        void clockHalfFrame() override {}

        uint8_t output() const override { return level; }    // 0..127

    private:
        void restart();
        void clockOutput();

        static const uint16_t RATES[16];        // Em ciclos da CPU (NTSC)

        Timer timer;

        bool     irqEnabled = false;
        bool     loop       = false;
        bool     irq        = false;

        uint16_t startAddress   = 0xC000;
        uint16_t sampleLength   = 1;
        uint16_t currentAddress = 0xC000;
        uint16_t bytesRemaining = 0;

        uint8_t  buffer      = 0;
        bool     bufferEmpty = true;

        uint8_t  shifter       = 0;
        uint8_t  bitsRemaining = 8;
        bool     silence       = true;
        uint8_t  level         = 0;
};
