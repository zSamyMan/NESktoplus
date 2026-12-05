#include "core/cpu/AddressingMode.h"
#include "core/cpu/CpuContext.h"

namespace
{
    std::string hex(uint32_t n, uint8_t digits)
    {
        std::string s(digits, '0');
        for (int i = digits - 1; i >= 0; i--, n >>= 4)
            s[i] = "0123456789ABCDEF"[n & 0xF];
        return s;
    }

    // Lê dois bytes (little endian) a partir de PC
    uint16_t fetchWord(CpuContext& cpu)
    {
        uint16_t low_byte  = cpu.fetchByte();
        uint16_t high_byte = cpu.fetchByte();
        return (high_byte << 8) | low_byte;
    }

    bool samePage(uint16_t a, uint16_t b)
    {
        return (a & 0xFF00) == (b & 0xFF00);
    }
}

// ---------------------------------------------------------------------------
// Implied / Accumulator
// ---------------------------------------------------------------------------

AddressingResult Implied::resolve(CpuContext&) const
{
    return { Operand::implied(), false };
}

std::string Implied::format(uint16_t, uint16_t) const
{
    return "";
}

AddressingResult Accumulator::resolve(CpuContext& cpu) const
{
    return { Operand::accumulator(cpu), false };
}

std::string Accumulator::format(uint16_t, uint16_t) const
{
    return "A";
}

// ---------------------------------------------------------------------------
// Immediate: o dado é o próprio byte seguinte ao opcode
// ---------------------------------------------------------------------------

AddressingResult Immediate::resolve(CpuContext& cpu) const
{
    uint16_t address = cpu.getPC();
    cpu.setPC(address + 1);
    return { Operand::memory(cpu, address), false };
}

std::string Immediate::format(uint16_t operand, uint16_t) const
{
    return "#$" + hex(operand, 2);
}

// ---------------------------------------------------------------------------
// Zero Page (ZP0, ZPX, ZPY): o endereço sempre dá a volta dentro da página 0
// ---------------------------------------------------------------------------

AddressingResult ZeroPageBase::resolve(CpuContext& cpu) const
{
    uint16_t address = (cpu.fetchByte() + index(cpu)) & 0x00FF;
    return { Operand::memory(cpu, address), false };
}

std::string ZeroPageBase::format(uint16_t operand, uint16_t) const
{
    return "$" + hex(operand, 2) + indexSuffix();
}

uint8_t ZeroPageX::index(const CpuContext& cpu) const { return cpu.getX(); }
uint8_t ZeroPageY::index(const CpuContext& cpu) const { return cpu.getY(); }

// ---------------------------------------------------------------------------
// Relative: deslocamento com sinal (-128..127) a partir da próxima instrução.
// O operando resultante já aponta para o destino do desvio.
// ---------------------------------------------------------------------------

AddressingResult Relative::resolve(CpuContext& cpu) const
{
    uint16_t offset = cpu.fetchByte();
    if (offset & 0x80)
        offset |= 0xFF00;

    uint16_t target = cpu.getPC() + offset;
    return { Operand::memory(cpu, target), false };
}

std::string Relative::format(uint16_t operand, uint16_t nextAddr) const
{
    uint16_t target = nextAddr + static_cast<int8_t>(operand & 0x00FF);
    return "$" + hex(operand, 2) + " [$" + hex(target, 4) + "]";
}

// ---------------------------------------------------------------------------
// Indexed Indirect (zp, X): o ponteiro fica na página 0, indexado por X
// ---------------------------------------------------------------------------

AddressingResult IndexedIndirectX::resolve(CpuContext& cpu) const
{
    uint16_t t = cpu.fetchByte();
    uint16_t x = cpu.getX();

    uint16_t low_byte  = cpu.read((t + x)     & 0x00FF);
    uint16_t high_byte = cpu.read((t + x + 1) & 0x00FF);

    return { Operand::memory(cpu, (high_byte << 8) | low_byte), false };
}

std::string IndexedIndirectX::format(uint16_t operand, uint16_t) const
{
    return "($" + hex(operand, 2) + ", X)";
}

// ---------------------------------------------------------------------------
// Indirect Indexed (zp), Y: o ponteiro fica na página 0, Y é somado depois
// ---------------------------------------------------------------------------

AddressingResult IndirectIndexedY::resolve(CpuContext& cpu) const
{
    uint16_t t = cpu.fetchByte();

    uint16_t low_byte  = cpu.read(t       & 0x00FF);
    uint16_t high_byte = cpu.read((t + 1) & 0x00FF);

    uint16_t base    = (high_byte << 8) | low_byte;
    uint16_t address = base + cpu.getY();

    return { Operand::memory(cpu, address), !samePage(address, base) };
}

std::string IndirectIndexedY::format(uint16_t operand, uint16_t) const
{
    return "($" + hex(operand, 2) + "), Y";
}

// ---------------------------------------------------------------------------
// Absolute (ABS, ABX, ABY)
// ---------------------------------------------------------------------------

AddressingResult AbsoluteBase::resolve(CpuContext& cpu) const
{
    uint16_t base    = fetchWord(cpu);
    uint16_t address = base + index(cpu);
    return { Operand::memory(cpu, address), !samePage(address, base) };
}

std::string AbsoluteBase::format(uint16_t operand, uint16_t) const
{
    return "$" + hex(operand, 4) + indexSuffix();
}

uint8_t AbsoluteX::index(const CpuContext& cpu) const { return cpu.getX(); }
uint8_t AbsoluteY::index(const CpuContext& cpu) const { return cpu.getY(); }

// ---------------------------------------------------------------------------
// Indirect: usado apenas por JMP. Reproduz o bug do hardware original: se o
// ponteiro estiver no fim de uma página ($xxFF), o byte alto é lido do início
// da mesma página em vez da página seguinte.
// ---------------------------------------------------------------------------

AddressingResult Indirect::resolve(CpuContext& cpu) const
{
    uint16_t ptr = fetchWord(cpu);

    uint16_t high_addr = ((ptr & 0x00FF) == 0x00FF) ? (ptr & 0xFF00) : (ptr + 1);
    uint16_t address   = (cpu.read(high_addr) << 8) | cpu.read(ptr);

    return { Operand::memory(cpu, address), false };
}

std::string Indirect::format(uint16_t operand, uint16_t) const
{
    return "($" + hex(operand, 4) + ")";
}

// ---------------------------------------------------------------------------
// Instâncias compartilhadas
// ---------------------------------------------------------------------------
namespace AddrMode
{
    const Implied          IMP;
    const Accumulator      ACC;
    const Immediate        IMM;
    const ZeroPage         ZP0;
    const ZeroPageX        ZPX;
    const ZeroPageY        ZPY;
    const Relative         REL;
    const Absolute         ABS;
    const AbsoluteX        ABX;
    const AbsoluteY        ABY;
    const Indirect         IND;
    const IndexedIndirectX IZX;
    const IndirectIndexedY IZY;
}
