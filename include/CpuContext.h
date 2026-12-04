#pragma once
#include <cstdint>

// Contrato que a CPU oferece aos objetos que trabalham sobre ela (modos de
// endereçamento, operandos e operações). Eles enxergam apenas esta interface,
// e não o estado interno completo do R2A03.
class CpuContext
{
    public:
        virtual ~CpuContext() = default;

        // Bits do registrador de status
        enum FLAGS
        {
            C = (1 << 0), // CARRY
            Z = (1 << 1), // ZERO
            I = (1 << 2), // DISABLE INTERRUPT
            D = (1 << 3), // MODO DECIMAL ( Não utilizado pelo R2A03 )
            B = (1 << 4), // BREAK
            U = (1 << 5), // UNUSED
            V = (1 << 6), // OVERFLOW
            N = (1 << 7), // NEGATIVO
        };

        // Acesso ao barramento
        virtual uint8_t read(uint16_t addr) = 0;
        virtual void    write(uint16_t addr, uint8_t data) = 0;

        // Lê o byte apontado por PC e avança PC
        virtual uint8_t fetchByte() = 0;

        // Registradores
        virtual uint16_t getPC() const = 0;
        virtual void     setPC(uint16_t value) = 0;

        virtual uint8_t getA() const = 0;
        virtual void    setA(uint8_t value) = 0;

        virtual uint8_t getX() const = 0;
        virtual void    setX(uint8_t value) = 0;

        virtual uint8_t getY() const = 0;
        virtual void    setY(uint8_t value) = 0;

        virtual uint8_t getSP() const = 0;
        virtual void    setSP(uint8_t value) = 0;

        // Registrador de status: inteiro ou bit a bit
        virtual uint8_t getStatus() const = 0;
        virtual void    setStatus(uint8_t value) = 0;
        virtual bool    getFlag(FLAGS flag) const = 0;
        virtual void    setFlag(FLAGS flag, bool value) = 0;

        // Pilha (página $01)
        virtual void    push(uint8_t value) = 0;
        virtual uint8_t pop() = 0;

        // Ciclos além do custo base da instrução (usado pelos desvios)
        virtual void addCycles(uint8_t count) = 0;
};
