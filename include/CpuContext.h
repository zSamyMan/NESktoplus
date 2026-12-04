#pragma once
#include <cstdint>

// Contrato mínimo que a CPU oferece aos objetos que trabalham sobre ela
// (modos de endereçamento e operandos). Eles enxergam apenas esta interface,
// e não o estado interno completo do R2A03.
class CpuContext
{
    public:
        virtual ~CpuContext() = default;

        // Acesso ao barramento
        virtual uint8_t read(uint16_t addr) = 0;
        virtual void    write(uint16_t addr, uint8_t data) = 0;

        // Lê o byte apontado por PC e avança PC
        virtual uint8_t fetchByte() = 0;

        virtual uint16_t getPC() const = 0;
        virtual void     setPC(uint16_t value) = 0;

        virtual uint8_t getA() const = 0;
        virtual void    setA(uint8_t value) = 0;

        virtual uint8_t getX() const = 0;
        virtual uint8_t getY() const = 0;
};
