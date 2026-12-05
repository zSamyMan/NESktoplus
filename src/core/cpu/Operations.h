#pragma once
#include "core/cpu/OperationAbstract.h"

// Registradores de 8 bits endereçáveis pelas famílias de operações abaixo
enum class Register { A, X, Y, SP };

// ===========================================================================
// Famílias em que o COMPORTAMENTO varia: Template Method.
// A base implementa o algoritmo comum e as subclasses fornecem o passo que muda.
// ===========================================================================

// ADC e SBC: A <- A + M' + C, com M' fornecido pela subclasse
class AddWithCarry : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const final;
        std::string mnemonic() const override { return "ADC"; }

    protected:
        virtual uint8_t prepare(uint8_t value) const { return value; }
};

class SubtractWithCarry : public AddWithCarry
{
    public:
        std::string mnemonic() const override { return "SBC"; }

    protected:
        // A - M - (1 - C)  ==  A + ~M + C  (complemento de dois)
        uint8_t prepare(uint8_t value) const override { return value ^ 0xFF; }
};

// AND, ORA e EOR: A <- A (op) M
class LogicalOperation : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const final;

    protected:
        virtual uint8_t combine(uint8_t a, uint8_t m) const = 0;
};

class LogicalAnd : public LogicalOperation
{
    public:
        std::string mnemonic() const override { return "AND"; }
    protected:
        uint8_t combine(uint8_t a, uint8_t m) const override { return a & m; }
};

class LogicalOr : public LogicalOperation
{
    public:
        std::string mnemonic() const override { return "ORA"; }
    protected:
        uint8_t combine(uint8_t a, uint8_t m) const override { return a | m; }
};

class ExclusiveOr : public LogicalOperation
{
    public:
        std::string mnemonic() const override { return "EOR"; }
    protected:
        uint8_t combine(uint8_t a, uint8_t m) const override { return a ^ m; }
};

// ASL, LSR, ROL e ROR: lê, desloca, atualiza C/Z/N e escreve de volta
// (no acumulador ou na memória, conforme o Operand)
class ShiftOperation : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const final;

    protected:
        virtual uint8_t shift(uint8_t value, bool carry_in, bool& carry_out) const = 0;
};

class ShiftLeft : public ShiftOperation
{
    public:
        std::string mnemonic() const override { return "ASL"; }
    protected:
        uint8_t shift(uint8_t value, bool carry_in, bool& carry_out) const override;
};

class ShiftRight : public ShiftOperation
{
    public:
        std::string mnemonic() const override { return "LSR"; }
    protected:
        uint8_t shift(uint8_t value, bool carry_in, bool& carry_out) const override;
};

class RotateLeft : public ShiftOperation
{
    public:
        std::string mnemonic() const override { return "ROL"; }
    protected:
        uint8_t shift(uint8_t value, bool carry_in, bool& carry_out) const override;
};

class RotateRight : public ShiftOperation
{
    public:
        std::string mnemonic() const override { return "ROR"; }
    protected:
        uint8_t shift(uint8_t value, bool carry_in, bool& carry_out) const override;
};

// Classes parametrizadas pelo construtor.
// Cada instância (LDA, LDX, LDY...) é um objeto configurado de forma diferente.

// Base para operações cujo mnemônico é definido na construção
class NamedOperation : public Operation
{
    public:
        std::string mnemonic() const override { return mnemonic_; }

    protected:
        explicit NamedOperation(const char* mnemonic) : mnemonic_(mnemonic) {}

        static uint8_t readRegister(const CpuContext& cpu, Register reg);
        static void    writeRegister(CpuContext& cpu, Register reg, uint8_t value);

    private:
        const char* mnemonic_;
};

// BCC, BCS, BEQ, BNE, BMI, BPL, BVC, BVS: desvia se flag == expected
class Branch : public NamedOperation
{
    public:
        Branch(const char* mnemonic, CpuContext::FLAGS flag, bool expected)
            : NamedOperation(mnemonic), flag_(flag), expected_(expected) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        CpuContext::FLAGS flag_;
        bool              expected_;
};

// CLC, CLD, CLI, CLV, SEC, SED, SEI
class FlagOperation : public NamedOperation
{
    public:
        FlagOperation(const char* mnemonic, CpuContext::FLAGS flag, bool value)
            : NamedOperation(mnemonic), flag_(flag), value_(value) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        CpuContext::FLAGS flag_;
        bool              value_;
};

// LDA, LDX, LDY
class Load : public NamedOperation
{
    public:
        Load(const char* mnemonic, Register target)
            : NamedOperation(mnemonic), target_(target) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        Register target_;
};

// STA, STX, STY
class Store : public NamedOperation
{
    public:
        Store(const char* mnemonic, Register source)
            : NamedOperation(mnemonic), source_(source) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        Register source_;
};

// TAX, TAY, TSX, TXA, TYA, TXS (TXS não altera flags)
class Transfer : public NamedOperation
{
    public:
        Transfer(const char* mnemonic, Register source, Register target, bool updates_flags = true)
            : NamedOperation(mnemonic), source_(source), target_(target), updates_flags_(updates_flags) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        Register source_;
        Register target_;
        bool     updates_flags_;
};

// INX, INY, DEX, DEY
class RegisterStep : public NamedOperation
{
    public:
        RegisterStep(const char* mnemonic, Register target, int8_t delta)
            : NamedOperation(mnemonic), target_(target), delta_(delta) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        Register target_;
        int8_t   delta_;
};

// INC, DEC
class MemoryStep : public NamedOperation
{
    public:
        MemoryStep(const char* mnemonic, int8_t delta)
            : NamedOperation(mnemonic), delta_(delta) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        int8_t delta_;
};

// CMP, CPX, CPY
class Compare : public NamedOperation
{
    public:
        Compare(const char* mnemonic, Register reg, bool accepts_extra_cycle)
            : NamedOperation(mnemonic), reg_(reg), accepts_extra_cycle_(accepts_extra_cycle) {}

        bool execute(CpuContext& cpu, Operand& operand) const override;

    private:
        Register reg_;
        bool     accepts_extra_cycle_;
};

// Operações únicas

class BitTest : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "BIT"; }
};

class ForceBreak : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "BRK"; }
};

class Jump : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "JMP"; }
};

class JumpToSubroutine : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "JSR"; }
};

class ReturnFromSubroutine : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "RTS"; }
};

class ReturnFromInterrupt : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "RTI"; }
};

class PushAccumulator : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "PHA"; }
};

class PushStatus : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "PHP"; }
};

class PullAccumulator : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "PLA"; }
};

class PullStatus : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "PLP"; }
};

class NoOperation : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "NOP"; }
};

class IllegalOperation : public Operation
{
    public:
        bool execute(CpuContext& cpu, Operand& operand) const override;
        std::string mnemonic() const override { return "???"; }
};

// Instâncias compartilhadas usadas pela tabela de opcodes
namespace Op
{
    extern const AddWithCarry      ADC;
    extern const SubtractWithCarry SBC;

    extern const LogicalAnd  AND;
    extern const LogicalOr   ORA;
    extern const ExclusiveOr EOR;

    extern const ShiftLeft   ASL;
    extern const ShiftRight  LSR;
    extern const RotateLeft  ROL;
    extern const RotateRight ROR;

    extern const Branch BCC, BCS, BEQ, BNE, BMI, BPL, BVC, BVS;

    extern const FlagOperation CLC, CLD, CLI, CLV, SEC, SED, SEI;

    extern const Load  LDA, LDX, LDY;
    extern const Store STA, STX, STY;

    extern const Transfer TAX, TAY, TSX, TXA, TYA, TXS;

    extern const RegisterStep INX, INY, DEX, DEY;
    extern const MemoryStep   INC, DEC;

    extern const Compare CMP, CPX, CPY;

    extern const BitTest              BIT;
    extern const ForceBreak           BRK;
    extern const Jump                 JMP;
    extern const JumpToSubroutine     JSR;
    extern const ReturnFromSubroutine RTS;
    extern const ReturnFromInterrupt  RTI;
    extern const PushAccumulator      PHA;
    extern const PushStatus           PHP;
    extern const PullAccumulator      PLA;
    extern const PullStatus           PLP;
    extern const NoOperation          NOP;
    extern const IllegalOperation     XXX;
}
