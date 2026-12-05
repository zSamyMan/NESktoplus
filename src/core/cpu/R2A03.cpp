#include "core/cpu/R2A03.h"
#include "core/bus/bus.h"
#include "core/cpu/AddressingMode.h"
#include "core/cpu/Operations.h"

R2A03::R2A03()
{
    namespace op = Op;
    namespace am = AddrMode;
    lookup =
    {
        { "BRK", op::BRK, am::IMM, 7 },{ "ORA", op::ORA, am::IZX, 6 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 3 },{ "ORA", op::ORA, am::ZP0, 3 },{ "ASL", op::ASL, am::ZP0, 5 },{ "???", op::XXX, am::IMP, 5 },{ "PHP", op::PHP, am::IMP, 3 },{ "ORA", op::ORA, am::IMM, 2 },{ "ASL", op::ASL, am::ACC, 2 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::NOP, am::IMP, 4 },{ "ORA", op::ORA, am::ABS, 4 },{ "ASL", op::ASL, am::ABS, 6 },{ "???", op::XXX, am::IMP, 6 },
		{ "BPL", op::BPL, am::REL, 2 },{ "ORA", op::ORA, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 4 },{ "ORA", op::ORA, am::ZPX, 4 },{ "ASL", op::ASL, am::ZPX, 6 },{ "???", op::XXX, am::IMP, 6 },{ "CLC", op::CLC, am::IMP, 2 },{ "ORA", op::ORA, am::ABY, 4 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 7 },{ "???", op::NOP, am::IMP, 4 },{ "ORA", op::ORA, am::ABX, 4 },{ "ASL", op::ASL, am::ABX, 7 },{ "???", op::XXX, am::IMP, 7 },
		{ "JSR", op::JSR, am::ABS, 6 },{ "AND", op::AND, am::IZX, 6 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "BIT", op::BIT, am::ZP0, 3 },{ "AND", op::AND, am::ZP0, 3 },{ "ROL", op::ROL, am::ZP0, 5 },{ "???", op::XXX, am::IMP, 5 },{ "PLP", op::PLP, am::IMP, 4 },{ "AND", op::AND, am::IMM, 2 },{ "ROL", op::ROL, am::ACC, 2 },{ "???", op::XXX, am::IMP, 2 },{ "BIT", op::BIT, am::ABS, 4 },{ "AND", op::AND, am::ABS, 4 },{ "ROL", op::ROL, am::ABS, 6 },{ "???", op::XXX, am::IMP, 6 },
		{ "BMI", op::BMI, am::REL, 2 },{ "AND", op::AND, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 4 },{ "AND", op::AND, am::ZPX, 4 },{ "ROL", op::ROL, am::ZPX, 6 },{ "???", op::XXX, am::IMP, 6 },{ "SEC", op::SEC, am::IMP, 2 },{ "AND", op::AND, am::ABY, 4 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 7 },{ "???", op::NOP, am::IMP, 4 },{ "AND", op::AND, am::ABX, 4 },{ "ROL", op::ROL, am::ABX, 7 },{ "???", op::XXX, am::IMP, 7 },
		{ "RTI", op::RTI, am::IMP, 6 },{ "EOR", op::EOR, am::IZX, 6 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 3 },{ "EOR", op::EOR, am::ZP0, 3 },{ "LSR", op::LSR, am::ZP0, 5 },{ "???", op::XXX, am::IMP, 5 },{ "PHA", op::PHA, am::IMP, 3 },{ "EOR", op::EOR, am::IMM, 2 },{ "LSR", op::LSR, am::ACC, 2 },{ "???", op::XXX, am::IMP, 2 },{ "JMP", op::JMP, am::ABS, 3 },{ "EOR", op::EOR, am::ABS, 4 },{ "LSR", op::LSR, am::ABS, 6 },{ "???", op::XXX, am::IMP, 6 },
		{ "BVC", op::BVC, am::REL, 2 },{ "EOR", op::EOR, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 4 },{ "EOR", op::EOR, am::ZPX, 4 },{ "LSR", op::LSR, am::ZPX, 6 },{ "???", op::XXX, am::IMP, 6 },{ "CLI", op::CLI, am::IMP, 2 },{ "EOR", op::EOR, am::ABY, 4 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 7 },{ "???", op::NOP, am::IMP, 4 },{ "EOR", op::EOR, am::ABX, 4 },{ "LSR", op::LSR, am::ABX, 7 },{ "???", op::XXX, am::IMP, 7 },
		{ "RTS", op::RTS, am::IMP, 6 },{ "ADC", op::ADC, am::IZX, 6 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 3 },{ "ADC", op::ADC, am::ZP0, 3 },{ "ROR", op::ROR, am::ZP0, 5 },{ "???", op::XXX, am::IMP, 5 },{ "PLA", op::PLA, am::IMP, 4 },{ "ADC", op::ADC, am::IMM, 2 },{ "ROR", op::ROR, am::ACC, 2 },{ "???", op::XXX, am::IMP, 2 },{ "JMP", op::JMP, am::IND, 5 },{ "ADC", op::ADC, am::ABS, 4 },{ "ROR", op::ROR, am::ABS, 6 },{ "???", op::XXX, am::IMP, 6 },
		{ "BVS", op::BVS, am::REL, 2 },{ "ADC", op::ADC, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 4 },{ "ADC", op::ADC, am::ZPX, 4 },{ "ROR", op::ROR, am::ZPX, 6 },{ "???", op::XXX, am::IMP, 6 },{ "SEI", op::SEI, am::IMP, 2 },{ "ADC", op::ADC, am::ABY, 4 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 7 },{ "???", op::NOP, am::IMP, 4 },{ "ADC", op::ADC, am::ABX, 4 },{ "ROR", op::ROR, am::ABX, 7 },{ "???", op::XXX, am::IMP, 7 },
		{ "???", op::NOP, am::IMP, 2 },{ "STA", op::STA, am::IZX, 6 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 6 },{ "STY", op::STY, am::ZP0, 3 },{ "STA", op::STA, am::ZP0, 3 },{ "STX", op::STX, am::ZP0, 3 },{ "???", op::XXX, am::IMP, 3 },{ "DEY", op::DEY, am::IMP, 2 },{ "???", op::NOP, am::IMP, 2 },{ "TXA", op::TXA, am::IMP, 2 },{ "???", op::XXX, am::IMP, 2 },{ "STY", op::STY, am::ABS, 4 },{ "STA", op::STA, am::ABS, 4 },{ "STX", op::STX, am::ABS, 4 },{ "???", op::XXX, am::IMP, 4 },
		{ "BCC", op::BCC, am::REL, 2 },{ "STA", op::STA, am::IZY, 6 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 6 },{ "STY", op::STY, am::ZPX, 4 },{ "STA", op::STA, am::ZPX, 4 },{ "STX", op::STX, am::ZPY, 4 },{ "???", op::XXX, am::IMP, 4 },{ "TYA", op::TYA, am::IMP, 2 },{ "STA", op::STA, am::ABY, 5 },{ "TXS", op::TXS, am::IMP, 2 },{ "???", op::XXX, am::IMP, 5 },{ "???", op::NOP, am::IMP, 5 },{ "STA", op::STA, am::ABX, 5 },{ "???", op::XXX, am::IMP, 5 },{ "???", op::XXX, am::IMP, 5 },
		{ "LDY", op::LDY, am::IMM, 2 },{ "LDA", op::LDA, am::IZX, 6 },{ "LDX", op::LDX, am::IMM, 2 },{ "???", op::XXX, am::IMP, 6 },{ "LDY", op::LDY, am::ZP0, 3 },{ "LDA", op::LDA, am::ZP0, 3 },{ "LDX", op::LDX, am::ZP0, 3 },{ "???", op::XXX, am::IMP, 3 },{ "TAY", op::TAY, am::IMP, 2 },{ "LDA", op::LDA, am::IMM, 2 },{ "TAX", op::TAX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 2 },{ "LDY", op::LDY, am::ABS, 4 },{ "LDA", op::LDA, am::ABS, 4 },{ "LDX", op::LDX, am::ABS, 4 },{ "???", op::XXX, am::IMP, 4 },
		{ "BCS", op::BCS, am::REL, 2 },{ "LDA", op::LDA, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 5 },{ "LDY", op::LDY, am::ZPX, 4 },{ "LDA", op::LDA, am::ZPX, 4 },{ "LDX", op::LDX, am::ZPY, 4 },{ "???", op::XXX, am::IMP, 4 },{ "CLV", op::CLV, am::IMP, 2 },{ "LDA", op::LDA, am::ABY, 4 },{ "TSX", op::TSX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 4 },{ "LDY", op::LDY, am::ABX, 4 },{ "LDA", op::LDA, am::ABX, 4 },{ "LDX", op::LDX, am::ABY, 4 },{ "???", op::XXX, am::IMP, 4 },
		{ "CPY", op::CPY, am::IMM, 2 },{ "CMP", op::CMP, am::IZX, 6 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "CPY", op::CPY, am::ZP0, 3 },{ "CMP", op::CMP, am::ZP0, 3 },{ "DEC", op::DEC, am::ZP0, 5 },{ "???", op::XXX, am::IMP, 5 },{ "INY", op::INY, am::IMP, 2 },{ "CMP", op::CMP, am::IMM, 2 },{ "DEX", op::DEX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 2 },{ "CPY", op::CPY, am::ABS, 4 },{ "CMP", op::CMP, am::ABS, 4 },{ "DEC", op::DEC, am::ABS, 6 },{ "???", op::XXX, am::IMP, 6 },
		{ "BNE", op::BNE, am::REL, 2 },{ "CMP", op::CMP, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 4 },{ "CMP", op::CMP, am::ZPX, 4 },{ "DEC", op::DEC, am::ZPX, 6 },{ "???", op::XXX, am::IMP, 6 },{ "CLD", op::CLD, am::IMP, 2 },{ "CMP", op::CMP, am::ABY, 4 },{ "NOP", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 7 },{ "???", op::NOP, am::IMP, 4 },{ "CMP", op::CMP, am::ABX, 4 },{ "DEC", op::DEC, am::ABX, 7 },{ "???", op::XXX, am::IMP, 7 },
		{ "CPX", op::CPX, am::IMM, 2 },{ "SBC", op::SBC, am::IZX, 6 },{ "???", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "CPX", op::CPX, am::ZP0, 3 },{ "SBC", op::SBC, am::ZP0, 3 },{ "INC", op::INC, am::ZP0, 5 },{ "???", op::XXX, am::IMP, 5 },{ "INX", op::INX, am::IMP, 2 },{ "SBC", op::SBC, am::IMM, 2 },{ "NOP", op::NOP, am::IMP, 2 },{ "???", op::SBC, am::IMM, 2 },{ "CPX", op::CPX, am::ABS, 4 },{ "SBC", op::SBC, am::ABS, 4 },{ "INC", op::INC, am::ABS, 6 },{ "???", op::XXX, am::IMP, 6 },
		{ "BEQ", op::BEQ, am::REL, 2 },{ "SBC", op::SBC, am::IZY, 5 },{ "???", op::XXX, am::IMP, 2 },{ "???", op::XXX, am::IMP, 8 },{ "???", op::NOP, am::IMP, 4 },{ "SBC", op::SBC, am::ZPX, 4 },{ "INC", op::INC, am::ZPX, 6 },{ "???", op::XXX, am::IMP, 6 },{ "SED", op::SED, am::IMP, 2 },{ "SBC", op::SBC, am::ABY, 4 },{ "NOP", op::NOP, am::IMP, 2 },{ "???", op::XXX, am::IMP, 7 },{ "???", op::NOP, am::IMP, 4 },{ "SBC", op::SBC, am::ABX, 4 },{ "INC", op::INC, am::ABX, 7 },{ "???", op::XXX, am::IMP, 7 },
    };
}

R2A03::~R2A03()
{

}

// ---------------------------------------------------------------------------
// Implementação do contrato CpuContext
// ---------------------------------------------------------------------------

uint8_t R2A03::read(uint16_t addr)
{
    return bus->cpuRead(addr, false);
}

void R2A03::write(uint16_t addr, uint8_t data)
{
    bus->cpuWrite(addr, data);
}

uint8_t R2A03::fetchByte()
{
    return read(program_counter++);
}

bool R2A03::getFlag(FLAGS flag) const
{
    return (status_register & flag) != 0;
}

void R2A03::setFlag(FLAGS flag, bool value)
{
    if (value)
        status_register |= flag;
    else
        status_register &= ~flag;
}

void R2A03::push(uint8_t value)
{
    write(0x0100 + stack_pointer, value);
    stack_pointer--;
}

uint8_t R2A03::pop()
{
    stack_pointer++;
    return read(0x0100 + stack_pointer);
}

void R2A03::addCycles(uint8_t count)
{
    cycles += count;
}

// ---------------------------------------------------------------------------
// Execução
// ---------------------------------------------------------------------------

void R2A03::clock()
{
    if (cycles == 0)
    {
        uint8_t opcode = fetchByte();

        // Desvios podem somar ciclos durante a execução (addCycles), por isso
        // o custo devolvido é acumulado em vez de atribuído
        uint8_t cost = lookup[opcode].execute(*this);
        cycles += cost;
    }

    cycles--;
}

void R2A03::reset()
{
    accumulator     = 0;
    x_register      = 0;
    y_register      = 0;
    stack_pointer   = 0xFD;
    status_register = U | I;    // O reset mascara as IRQs

    program_counter = readVector(0xFFFC);

    cycles = 8;
}

void R2A03::interrupt_request()
{
    if (!getFlag(I))
        serviceInterrupt(0xFFFE, 7);
}

void R2A03::n_maskable_interrupt()
{
    serviceInterrupt(0xFFFA, 8);
}

// Salva PC e status na pilha e salta para o endereço guardado no vetor
void R2A03::serviceInterrupt(uint16_t vector, uint8_t cost)
{
    push((program_counter >> 8) & 0x00FF);
    push(program_counter & 0x00FF);

    setFlag(B, false);
    setFlag(U, true);
    setFlag(I, true);
    push(status_register);

    program_counter = readVector(vector);
    cycles = cost;
}

// Lê um endereço de 16 bits (little endian) de um vetor de interrupção
uint16_t R2A03::readVector(uint16_t vector)
{
    uint16_t low_byte  = read(vector + 0);
    uint16_t high_byte = read(vector + 1);
    return (high_byte << 8) | low_byte;
}

bool R2A03::complete() const
{
    return cycles == 0;
}

std::map<uint16_t, std::string> R2A03::disassemble(uint16_t nStart, uint16_t nStop)
{
    uint32_t addr = nStart;
    std::map<uint16_t, std::string> mapLines;
    uint16_t line_addr = 0;

    auto hex = [](uint32_t n, uint8_t d)
    {
        std::string s(d, '0');
        for (int i = d - 1; i >= 0; i--, n >>= 4)
            s[i] = "0123456789ABCDEF"[n & 0xF];
        return s;
    };

    while (addr <= (uint32_t)nStop)
    {
        line_addr = addr;
        std::string sInst = "$" + hex(addr, 4) + ": "; // Mostra endereço da instrução

        uint8_t opcode = bus->cpuRead(addr, true); addr++; // Mostra o mnemônico da instrução
        const AddressingMode& mode = lookup[opcode].addressingMode();

        // Lê os bytes de operando (little endian); quantos são é o modo quem diz
        uint16_t operand_bytes = 0x0000;
        for (uint8_t i = 0; i < mode.operandSize(); i++, addr++)
            operand_bytes |= (uint16_t)bus->cpuRead(addr, true) << (8 * i);

        sInst += lookup[opcode].name() + " " + mode.format(operand_bytes, addr) + " {" + mode.name() + "}";

        mapLines[line_addr] = sInst;
    }

    return mapLines;
}