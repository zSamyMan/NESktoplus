#pragma once
#include <cstdint>

// Sequenciador que gera os clocks de quarto e meio quadro (~240 Hz e ~120 Hz)
// e a IRQ do modo de 4 passos. Contagem em ciclos da CPU (NTSC).
class FrameCounter
{
    public:
        enum Event : uint8_t
        {
            NONE          = 0x00,
            QUARTER_FRAME = 0x01,
            HALF_FRAME    = 0x02,
        };

        void    reset();
        uint8_t write(uint8_t data);    // $4017: MI-- ----; devolve eventos imediatos
        uint8_t clock();                // Um ciclo da CPU; devolve os eventos do ciclo

        bool irqFlag() const { return irq; }
        void clearIrq()      { irq = false; }

    private:
        uint32_t cycle      = 0;
        bool     fiveStep   = false;
        bool     irqInhibit = false;
        bool     irq        = false;
};
