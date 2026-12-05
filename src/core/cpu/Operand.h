#pragma once
#include <cstdint>

class CpuContext;

// Resultado da resolução de um modo de endereçamento: diz ONDE está o dado
// sobre o qual a instrução opera. É uma classe concreta pequena, copiada por
// valor, cujo comportamento depende do seu tipo (Kind).
//
// A leitura é preguiçosa: o barramento só é acessado quando read() é chamado,
// então instruções como STA não fazem leituras indevidas.
class Operand
{
    public:
        enum class Kind
        {
            Implied,      // Não há operando (CLC, TAX, RTS...)
            Accumulator,  // O operando é o registrador A (ASL A, ROR A...)
            Memory,       // O operando está num endereço de memória
        };

        // Fábricas nomeadas: deixam explícito qual tipo está sendo criado
        static Operand implied();
        static Operand accumulator(CpuContext& cpu);
        static Operand memory(CpuContext& cpu, uint16_t address);

        Operand();   // Equivale a implied()

        Kind     kind() const { return kind_; }
        uint16_t address() const;          // Válido apenas para Kind::Memory

        uint8_t read() const;
        void    write(uint8_t value);

    private:
        Operand(Kind kind, CpuContext* cpu, uint16_t address);

        Kind        kind_;
        CpuContext* cpu_;
        uint16_t    address_;
};
