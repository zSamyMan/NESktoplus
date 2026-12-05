#pragma once
#include <cstdint>

// Estado da transferência OAM DMA ($4014): copia a página $XX00-$XXFF da
// CPU para a OAM, alternando um ciclo de leitura e um de escrita.
// A CPU fica suspensa durante os 513-514 ciclos da transferência.
class OamDma
{
    public:
        void start(uint8_t page);
        void reset();

        bool isActive() const   { return active; }
        bool isAligning() const { return aligning; }

        // Antes de começar, espera 1 ciclo, mais 1 se estiver em ciclo par
        void align(bool oddCycle) { if (oddCycle) aligning = false; }

        uint16_t sourceAddress() const { return (uint16_t(page) << 8) | offset; }

        void    load(uint8_t value) { latch = value; }
        uint8_t data() const        { return latch; }
        void    next();

    private:
        uint8_t page     = 0x00;
        uint8_t offset   = 0x00;
        uint8_t latch    = 0x00;
        bool    active   = false;
        bool    aligning = false;
};

inline void OamDma::start(uint8_t page)
{
    this->page = page;
    offset   = 0x00;
    active   = true;
    aligning = true;
}

inline void OamDma::reset()
{
    page = offset = latch = 0x00;
    active = aligning = false;
}

// Termina ao completar os 256 bytes (offset volta a 0)
inline void OamDma::next()
{
    offset++;
    if (offset == 0x00)
        active = false;
}
