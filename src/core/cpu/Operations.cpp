#include "core/cpu/Operations.h"
#include "core/cpu/Operand.h"

// Aritmética

bool AddWithCarry::execute(CpuContext& cpu, Operand& operand) const
{
    uint16_t a     = cpu.getA();
    uint16_t value = prepare(operand.read());
    uint16_t temp  = a + value + (cpu.getFlag(CpuContext::C) ? 1 : 0);

    cpu.setFlag(CpuContext::C, temp > 0x00FF);
    // Overflow: A e M têm o mesmo sinal e o resultado tem sinal diferente
    cpu.setFlag(CpuContext::V, (~(a ^ value) & (a ^ temp)) & 0x0080);
    updateZeroNegative(cpu, temp & 0x00FF);

    cpu.setA(temp & 0x00FF);
    return true;
}

// Lógicas

bool LogicalOperation::execute(CpuContext& cpu, Operand& operand) const
{
    uint8_t result = combine(cpu.getA(), operand.read());
    cpu.setA(result);
    updateZeroNegative(cpu, result);
    return true;
}

// Deslocamentos e rotações

bool ShiftOperation::execute(CpuContext& cpu, Operand& operand) const
{
    bool carry_out = false;
    uint8_t result = shift(operand.read(), cpu.getFlag(CpuContext::C), carry_out);

    cpu.setFlag(CpuContext::C, carry_out);
    updateZeroNegative(cpu, result);
    operand.write(result);
    return false;
}

uint8_t ShiftLeft::shift(uint8_t value, bool, bool& carry_out) const
{
    carry_out = value & 0x80;
    return value << 1;
}

uint8_t ShiftRight::shift(uint8_t value, bool, bool& carry_out) const
{
    carry_out = value & 0x01;
    return value >> 1;
}

uint8_t RotateLeft::shift(uint8_t value, bool carry_in, bool& carry_out) const
{
    carry_out = value & 0x80;
    return (value << 1) | (carry_in ? 0x01 : 0x00);
}

uint8_t RotateRight::shift(uint8_t value, bool carry_in, bool& carry_out) const
{
    carry_out = value & 0x01;
    return (value >> 1) | (carry_in ? 0x80 : 0x00);
}

// Acesso genérico a registradores

uint8_t NamedOperation::readRegister(const CpuContext& cpu, Register reg)
{
    switch (reg)
    {
        case Register::A:  return cpu.getA();
        case Register::X:  return cpu.getX();
        case Register::Y:  return cpu.getY();
        case Register::SP: return cpu.getSP();
    }
    return 0x00;
}

void NamedOperation::writeRegister(CpuContext& cpu, Register reg, uint8_t value)
{
    switch (reg)
    {
        case Register::A:  cpu.setA(value);  break;
        case Register::X:  cpu.setX(value);  break;
        case Register::Y:  cpu.setY(value);  break;
        case Register::SP: cpu.setSP(value); break;
    }
}

bool Branch::execute(CpuContext& cpu, Operand& operand) const
{
    if (cpu.getFlag(flag_) == expected_)
    {
        // Desvio tomado: +1 ciclo, e +1 se o destino estiver em outra página
        uint16_t target = operand.address();
        cpu.addCycles(1);

        if ((target & 0xFF00) != (cpu.getPC() & 0xFF00))
            cpu.addCycles(1);

        cpu.setPC(target);
    }
    return false;
}

bool FlagOperation::execute(CpuContext& cpu, Operand&) const
{
    cpu.setFlag(flag_, value_);
    return false;
}

bool Load::execute(CpuContext& cpu, Operand& operand) const
{
    uint8_t value = operand.read();
    writeRegister(cpu, target_, value);
    updateZeroNegative(cpu, value);
    return true;
}

bool Store::execute(CpuContext& cpu, Operand& operand) const
{
    operand.write(readRegister(cpu, source_));
    return false;
}

bool Transfer::execute(CpuContext& cpu, Operand&) const
{
    uint8_t value = readRegister(cpu, source_);
    writeRegister(cpu, target_, value);
    if (updates_flags_)
        updateZeroNegative(cpu, value);
    return false;
}

bool RegisterStep::execute(CpuContext& cpu, Operand&) const
{
    uint8_t value = readRegister(cpu, target_) + delta_;
    writeRegister(cpu, target_, value);
    updateZeroNegative(cpu, value);
    return false;
}

bool MemoryStep::execute(CpuContext& cpu, Operand& operand) const
{
    uint8_t value = operand.read() + delta_;
    operand.write(value);
    updateZeroNegative(cpu, value);
    return false;
}

bool Compare::execute(CpuContext& cpu, Operand& operand) const
{
    uint8_t reg   = readRegister(cpu, reg_);
    uint8_t value = operand.read();

    cpu.setFlag(CpuContext::C, reg >= value);
    updateZeroNegative(cpu, reg - value);
    return accepts_extra_cycle_;
}

// Operações únicas

bool BitTest::execute(CpuContext& cpu, Operand& operand) const
{
    uint8_t value = operand.read();
    cpu.setFlag(CpuContext::Z, (cpu.getA() & value) == 0x00);
    cpu.setFlag(CpuContext::N, value & (1 << 7));
    cpu.setFlag(CpuContext::V, value & (1 << 6));
    return false;
}

bool ForceBreak::execute(CpuContext& cpu, Operand&) const
{
    cpu.setPC(cpu.getPC() + 1);

    cpu.setFlag(CpuContext::I, true);
    cpu.push((cpu.getPC() >> 8) & 0x00FF);
    cpu.push(cpu.getPC() & 0x00FF);

    cpu.setFlag(CpuContext::B, true);
    cpu.push(cpu.getStatus());
    cpu.setFlag(CpuContext::B, false);

    cpu.setPC((uint16_t)cpu.read(0xFFFE) | ((uint16_t)cpu.read(0xFFFF) << 8));
    return false;
}

bool Jump::execute(CpuContext& cpu, Operand& operand) const
{
    cpu.setPC(operand.address());
    return false;
}

bool JumpToSubroutine::execute(CpuContext& cpu, Operand& operand) const
{
    // Empilha o endereço do último byte da instrução JSR
    uint16_t return_address = cpu.getPC() - 1;
    cpu.push((return_address >> 8) & 0x00FF);
    cpu.push(return_address & 0x00FF);

    cpu.setPC(operand.address());
    return false;
}

bool ReturnFromSubroutine::execute(CpuContext& cpu, Operand&) const
{
    uint16_t low_byte  = cpu.pop();
    uint16_t high_byte = cpu.pop();
    cpu.setPC(((high_byte << 8) | low_byte) + 1);
    return false;
}

bool ReturnFromInterrupt::execute(CpuContext& cpu, Operand&) const
{
    cpu.setStatus(cpu.pop());
    cpu.setFlag(CpuContext::B, false);
    cpu.setFlag(CpuContext::U, false);

    uint16_t low_byte  = cpu.pop();
    uint16_t high_byte = cpu.pop();
    cpu.setPC((high_byte << 8) | low_byte);
    return false;
}

bool PushAccumulator::execute(CpuContext& cpu, Operand&) const
{
    cpu.push(cpu.getA());
    return false;
}

bool PushStatus::execute(CpuContext& cpu, Operand&) const
{
    cpu.push(cpu.getStatus() | CpuContext::B | CpuContext::U);
    cpu.setFlag(CpuContext::B, false);
    cpu.setFlag(CpuContext::U, false);
    return false;
}

bool PullAccumulator::execute(CpuContext& cpu, Operand&) const
{
    uint8_t value = cpu.pop();
    cpu.setA(value);
    updateZeroNegative(cpu, value);
    return false;
}

bool PullStatus::execute(CpuContext& cpu, Operand&) const
{
    cpu.setStatus(cpu.pop());
    cpu.setFlag(CpuContext::U, true);
    return false;
}

bool NoOperation::execute(CpuContext&, Operand&) const
{
    // Aceita o ciclo extra: NOPs ilegais com modo absoluto indexado pagam
    // o cruzamento de página, não ocorre nos outros modos
    return true;
}

bool IllegalOperation::execute(CpuContext&, Operand&) const
{
    return false;
}

// Instâncias compartilhadas

namespace Op
{
    const AddWithCarry      ADC;
    const SubtractWithCarry SBC;

    const LogicalAnd  AND;
    const LogicalOr   ORA;
    const ExclusiveOr EOR;

    const ShiftLeft   ASL;
    const ShiftRight  LSR;
    const RotateLeft  ROL;
    const RotateRight ROR;

    const Branch BCC("BCC", CpuContext::C, false);
    const Branch BCS("BCS", CpuContext::C, true);
    const Branch BNE("BNE", CpuContext::Z, false);
    const Branch BEQ("BEQ", CpuContext::Z, true);
    const Branch BPL("BPL", CpuContext::N, false);
    const Branch BMI("BMI", CpuContext::N, true);
    const Branch BVC("BVC", CpuContext::V, false);
    const Branch BVS("BVS", CpuContext::V, true);

    const FlagOperation CLC("CLC", CpuContext::C, false);
    const FlagOperation CLD("CLD", CpuContext::D, false);
    const FlagOperation CLI("CLI", CpuContext::I, false);
    const FlagOperation CLV("CLV", CpuContext::V, false);
    const FlagOperation SEC("SEC", CpuContext::C, true);
    const FlagOperation SED("SED", CpuContext::D, true);
    const FlagOperation SEI("SEI", CpuContext::I, true);

    const Load LDA("LDA", Register::A);
    const Load LDX("LDX", Register::X);
    const Load LDY("LDY", Register::Y);

    const Store STA("STA", Register::A);
    const Store STX("STX", Register::X);
    const Store STY("STY", Register::Y);

    const Transfer TAX("TAX", Register::A,  Register::X);
    const Transfer TAY("TAY", Register::A,  Register::Y);
    const Transfer TSX("TSX", Register::SP, Register::X);
    const Transfer TXA("TXA", Register::X,  Register::A);
    const Transfer TYA("TYA", Register::Y,  Register::A);
    const Transfer TXS("TXS", Register::X,  Register::SP, false);

    const RegisterStep INX("INX", Register::X, +1);
    const RegisterStep INY("INY", Register::Y, +1);
    const RegisterStep DEX("DEX", Register::X, -1);
    const RegisterStep DEY("DEY", Register::Y, -1);

    const MemoryStep INC("INC", +1);
    const MemoryStep DEC("DEC", -1);

    const Compare CMP("CMP", Register::A, true);
    const Compare CPX("CPX", Register::X, false);
    const Compare CPY("CPY", Register::Y, false);

    const BitTest              BIT;
    const ForceBreak           BRK;
    const Jump                 JMP;
    const JumpToSubroutine     JSR;
    const ReturnFromSubroutine RTS;
    const ReturnFromInterrupt  RTI;
    const PushAccumulator      PHA;
    const PushStatus           PHP;
    const PullAccumulator      PLA;
    const PullStatus           PLP;
    const NoOperation          NOP;
    const IllegalOperation     XXX;
}
