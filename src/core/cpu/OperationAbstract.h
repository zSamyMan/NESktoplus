#pragma once
#include <cstdint>
#include <string>

#include "core/cpu/CpuContext.h"

class Operand;

class Operation
{
    public:
        virtual ~Operation() = default;

        // Executa a operação. Retorna true se ela aceita o ciclo extra
        // cobrado quando o modo de endereçamento cruza uma página.
        virtual bool execute(CpuContext& cpu, Operand& operand) const = 0;

        virtual std::string mnemonic() const = 0;

    protected:
        // Atualiza as flags Z e N a partir de um resultado de 8 bits,
        // comportamento compartilhado pela maioria das operações
        static void updateZeroNegative(CpuContext& cpu, uint8_t value)
        {
            cpu.setFlag(CpuContext::Z, value == 0x00);
            cpu.setFlag(CpuContext::N, value & 0x80);
        }
};
