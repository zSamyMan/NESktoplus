#pragma once
#include <cstdint>
#include <string>

class CpuContext;
class Operation;
class AddressingMode;

// Uma entrada da tabela de opcodes: composição de uma Operação (o que fazer)
// com um Modo de Endereçamento (sobre qual dado) e um custo base em ciclos.
class Instruction
{
    public:
        Instruction(const char* name, const Operation& operation,
                    const AddressingMode& mode, uint8_t cycles);

        // Executa a instrução e devolve quantos ciclos ela custa
        // (base + 1 se houve cruzamento de página e a operação o aceita)
        uint8_t execute(CpuContext& cpu) const;

        const std::string&    name() const           { return name_; }
        const AddressingMode& addressingMode() const { return *mode_; }

    private:
        std::string           name_;       // "???" para opcodes ilegais
        const Operation*      operation_;
        const AddressingMode* mode_;
        uint8_t               cycles_;
};
