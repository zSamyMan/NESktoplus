#pragma once
#include <cstdint>

// Contrato dos canais de som da APU
class Channel
{
    public:
        virtual ~Channel() = default;

        virtual void writeRegister(uint8_t reg, uint8_t data) = 0;    // reg = 0..3
        virtual void setEnabled(bool enabled) = 0;                    // $4015
        virtual bool active() const = 0;                              // Status em $4015

        virtual void clockTimer() = 0;          // Um ciclo da CPU
        virtual void clockQuarterFrame() = 0;   // Envelope / contador linear
        virtual void clockHalfFrame() = 0;      // Duração / varredura

        virtual uint8_t output() const = 0;     // Nível atual: 0..15 (DMC: 0..127)
};
