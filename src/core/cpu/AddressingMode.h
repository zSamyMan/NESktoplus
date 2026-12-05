#pragma once
#include <cstdint>
#include <string>

#include "core/cpu/Operand.h"

class CpuContext;

// O que um modo de endereçamento devolve ao ser resolvido
struct AddressingResult
{
    Operand operand;
    bool    pageCrossed = false;  // Pode custar um ciclo extra, se a operação aceitar
};

// Contrato de todos os modos de endereçamento do R2A03.
// Os modos não guardam estado: uma única instância de cada é compartilhada
// por todos os opcodes que a utilizam (ver namespace AddrMode abaixo).
class AddressingMode
{
    public:
        virtual ~AddressingMode() = default;

        // Consome os bytes de operando a partir de PC e indica onde está o dado
        virtual AddressingResult resolve(CpuContext& cpu) const = 0;

        // Informações para o disassembler
        virtual std::string name() const = 0;          // Ex.: "ZPX"
        virtual uint8_t     operandSize() const = 0;   // Bytes após o opcode (0, 1 ou 2)
        // operand: bytes lidos (little endian); nextAddr: endereço da próxima instrução
        virtual std::string format(uint16_t operand, uint16_t nextAddr) const = 0;
};

// ---------------------------------------------------------------------------
// Modos sem bytes de operando
// ---------------------------------------------------------------------------

class Implied : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "IMP"; }
        uint8_t     operandSize() const override { return 0; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

class Accumulator : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "ACC"; }
        uint8_t     operandSize() const override { return 0; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

// ---------------------------------------------------------------------------
// Modos com 1 byte de operando
// ---------------------------------------------------------------------------

class Immediate : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "IMM"; }
        uint8_t     operandSize() const override { return 1; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

// Base comum de ZP0, ZPX e ZPY (Template Method): só muda o registrador de índice
class ZeroPageBase : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const final;
        uint8_t     operandSize() const final { return 1; }
        std::string format(uint16_t operand, uint16_t nextAddr) const final;

    protected:
        virtual uint8_t     index(const CpuContext& cpu) const = 0;
        virtual std::string indexSuffix() const = 0;   // "", ", X" ou ", Y"
};

class ZeroPage : public ZeroPageBase
{
    public:
        std::string name() const override { return "ZP0"; }
    protected:
        uint8_t     index(const CpuContext&) const override { return 0; }
        std::string indexSuffix() const override { return ""; }
};

class ZeroPageX : public ZeroPageBase
{
    public:
        std::string name() const override { return "ZPX"; }
    protected:
        uint8_t     index(const CpuContext& cpu) const override;
        std::string indexSuffix() const override { return ", X"; }
};

class ZeroPageY : public ZeroPageBase
{
    public:
        std::string name() const override { return "ZPY"; }
    protected:
        uint8_t     index(const CpuContext& cpu) const override;
        std::string indexSuffix() const override { return ", Y"; }
};

class Relative : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "REL"; }
        uint8_t     operandSize() const override { return 1; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

class IndexedIndirectX : public AddressingMode   // (zp, X)
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "IZX"; }
        uint8_t     operandSize() const override { return 1; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

class IndirectIndexedY : public AddressingMode   // (zp), Y
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "IZY"; }
        uint8_t     operandSize() const override { return 1; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

// ---------------------------------------------------------------------------
// Modos com 2 bytes de operando
// ---------------------------------------------------------------------------

// Base comum de ABS, ABX e ABY (Template Method)
class AbsoluteBase : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const final;
        uint8_t     operandSize() const final { return 2; }
        std::string format(uint16_t operand, uint16_t nextAddr) const final;

    protected:
        virtual uint8_t     index(const CpuContext& cpu) const = 0;
        virtual std::string indexSuffix() const = 0;
};

class Absolute : public AbsoluteBase
{
    public:
        std::string name() const override { return "ABS"; }
    protected:
        uint8_t     index(const CpuContext&) const override { return 0; }
        std::string indexSuffix() const override { return ""; }
};

class AbsoluteX : public AbsoluteBase
{
    public:
        std::string name() const override { return "ABX"; }
    protected:
        uint8_t     index(const CpuContext& cpu) const override;
        std::string indexSuffix() const override { return ", X"; }
};

class AbsoluteY : public AbsoluteBase
{
    public:
        std::string name() const override { return "ABY"; }
    protected:
        uint8_t     index(const CpuContext& cpu) const override;
        std::string indexSuffix() const override { return ", Y"; }
};

class Indirect : public AddressingMode
{
    public:
        AddressingResult resolve(CpuContext& cpu) const override;
        std::string name() const override { return "IND"; }
        uint8_t     operandSize() const override { return 2; }
        std::string format(uint16_t operand, uint16_t nextAddr) const override;
};

// ---------------------------------------------------------------------------
// Instâncias compartilhadas (Flyweight), usadas pela tabela de opcodes
// ---------------------------------------------------------------------------
namespace AddrMode
{
    extern const Implied          IMP;
    extern const Accumulator      ACC;
    extern const Immediate        IMM;
    extern const ZeroPage         ZP0;
    extern const ZeroPageX        ZPX;
    extern const ZeroPageY        ZPY;
    extern const Relative         REL;
    extern const Absolute         ABS;
    extern const AbsoluteX        ABX;
    extern const AbsoluteY        ABY;
    extern const Indirect         IND;
    extern const IndexedIndirectX IZX;
    extern const IndirectIndexedY IZY;
}
