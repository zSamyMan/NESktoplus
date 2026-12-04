#include "R2A03.h"
#include "bus.h"

R2A03::R2A03()
{
    using addr = R2A03;
    namespace am = AddrMode;
    lookup =
    {
        { "BRK", &addr::BRK, &am::IMM, 7 },{ "ORA", &addr::ORA, &am::IZX, 6 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 3 },{ "ORA", &addr::ORA, &am::ZP0, 3 },{ "ASL", &addr::ASL, &am::ZP0, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "PHP", &addr::PHP, &am::IMP, 3 },{ "ORA", &addr::ORA, &am::IMM, 2 },{ "ASL", &addr::ASL, &am::ACC, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::NOP, &am::IMP, 4 },{ "ORA", &addr::ORA, &am::ABS, 4 },{ "ASL", &addr::ASL, &am::ABS, 6 },{ "???", &addr::XXX, &am::IMP, 6 },
		{ "BPL", &addr::BPL, &am::REL, 2 },{ "ORA", &addr::ORA, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 4 },{ "ORA", &addr::ORA, &am::ZPX, 4 },{ "ASL", &addr::ASL, &am::ZPX, 6 },{ "???", &addr::XXX, &am::IMP, 6 },{ "CLC", &addr::CLC, &am::IMP, 2 },{ "ORA", &addr::ORA, &am::ABY, 4 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 7 },{ "???", &addr::NOP, &am::IMP, 4 },{ "ORA", &addr::ORA, &am::ABX, 4 },{ "ASL", &addr::ASL, &am::ABX, 7 },{ "???", &addr::XXX, &am::IMP, 7 },
		{ "JSR", &addr::JSR, &am::ABS, 6 },{ "AND", &addr::AND, &am::IZX, 6 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "BIT", &addr::BIT, &am::ZP0, 3 },{ "AND", &addr::AND, &am::ZP0, 3 },{ "ROL", &addr::ROL, &am::ZP0, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "PLP", &addr::PLP, &am::IMP, 4 },{ "AND", &addr::AND, &am::IMM, 2 },{ "ROL", &addr::ROL, &am::ACC, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "BIT", &addr::BIT, &am::ABS, 4 },{ "AND", &addr::AND, &am::ABS, 4 },{ "ROL", &addr::ROL, &am::ABS, 6 },{ "???", &addr::XXX, &am::IMP, 6 },
		{ "BMI", &addr::BMI, &am::REL, 2 },{ "AND", &addr::AND, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 4 },{ "AND", &addr::AND, &am::ZPX, 4 },{ "ROL", &addr::ROL, &am::ZPX, 6 },{ "???", &addr::XXX, &am::IMP, 6 },{ "SEC", &addr::SEC, &am::IMP, 2 },{ "AND", &addr::AND, &am::ABY, 4 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 7 },{ "???", &addr::NOP, &am::IMP, 4 },{ "AND", &addr::AND, &am::ABX, 4 },{ "ROL", &addr::ROL, &am::ABX, 7 },{ "???", &addr::XXX, &am::IMP, 7 },
		{ "RTI", &addr::RTI, &am::IMP, 6 },{ "EOR", &addr::EOR, &am::IZX, 6 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 3 },{ "EOR", &addr::EOR, &am::ZP0, 3 },{ "LSR", &addr::LSR, &am::ZP0, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "PHA", &addr::PHA, &am::IMP, 3 },{ "EOR", &addr::EOR, &am::IMM, 2 },{ "LSR", &addr::LSR, &am::ACC, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "JMP", &addr::JMP, &am::ABS, 3 },{ "EOR", &addr::EOR, &am::ABS, 4 },{ "LSR", &addr::LSR, &am::ABS, 6 },{ "???", &addr::XXX, &am::IMP, 6 },
		{ "BVC", &addr::BVC, &am::REL, 2 },{ "EOR", &addr::EOR, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 4 },{ "EOR", &addr::EOR, &am::ZPX, 4 },{ "LSR", &addr::LSR, &am::ZPX, 6 },{ "???", &addr::XXX, &am::IMP, 6 },{ "CLI", &addr::CLI, &am::IMP, 2 },{ "EOR", &addr::EOR, &am::ABY, 4 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 7 },{ "???", &addr::NOP, &am::IMP, 4 },{ "EOR", &addr::EOR, &am::ABX, 4 },{ "LSR", &addr::LSR, &am::ABX, 7 },{ "???", &addr::XXX, &am::IMP, 7 },
		{ "RTS", &addr::RTS, &am::IMP, 6 },{ "ADC", &addr::ADC, &am::IZX, 6 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 3 },{ "ADC", &addr::ADC, &am::ZP0, 3 },{ "ROR", &addr::ROR, &am::ZP0, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "PLA", &addr::PLA, &am::IMP, 4 },{ "ADC", &addr::ADC, &am::IMM, 2 },{ "ROR", &addr::ROR, &am::ACC, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "JMP", &addr::JMP, &am::IND, 5 },{ "ADC", &addr::ADC, &am::ABS, 4 },{ "ROR", &addr::ROR, &am::ABS, 6 },{ "???", &addr::XXX, &am::IMP, 6 },
		{ "BVS", &addr::BVS, &am::REL, 2 },{ "ADC", &addr::ADC, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 4 },{ "ADC", &addr::ADC, &am::ZPX, 4 },{ "ROR", &addr::ROR, &am::ZPX, 6 },{ "???", &addr::XXX, &am::IMP, 6 },{ "SEI", &addr::SEI, &am::IMP, 2 },{ "ADC", &addr::ADC, &am::ABY, 4 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 7 },{ "???", &addr::NOP, &am::IMP, 4 },{ "ADC", &addr::ADC, &am::ABX, 4 },{ "ROR", &addr::ROR, &am::ABX, 7 },{ "???", &addr::XXX, &am::IMP, 7 },
		{ "???", &addr::NOP, &am::IMP, 2 },{ "STA", &addr::STA, &am::IZX, 6 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 6 },{ "STY", &addr::STY, &am::ZP0, 3 },{ "STA", &addr::STA, &am::ZP0, 3 },{ "STX", &addr::STX, &am::ZP0, 3 },{ "???", &addr::XXX, &am::IMP, 3 },{ "DEY", &addr::DEY, &am::IMP, 2 },{ "???", &addr::NOP, &am::IMP, 2 },{ "TXA", &addr::TXA, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "STY", &addr::STY, &am::ABS, 4 },{ "STA", &addr::STA, &am::ABS, 4 },{ "STX", &addr::STX, &am::ABS, 4 },{ "???", &addr::XXX, &am::IMP, 4 },
		{ "BCC", &addr::BCC, &am::REL, 2 },{ "STA", &addr::STA, &am::IZY, 6 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 6 },{ "STY", &addr::STY, &am::ZPX, 4 },{ "STA", &addr::STA, &am::ZPX, 4 },{ "STX", &addr::STX, &am::ZPY, 4 },{ "???", &addr::XXX, &am::IMP, 4 },{ "TYA", &addr::TYA, &am::IMP, 2 },{ "STA", &addr::STA, &am::ABY, 5 },{ "TXS", &addr::TXS, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 5 },{ "???", &addr::NOP, &am::IMP, 5 },{ "STA", &addr::STA, &am::ABX, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "???", &addr::XXX, &am::IMP, 5 },
		{ "LDY", &addr::LDY, &am::IMM, 2 },{ "LDA", &addr::LDA, &am::IZX, 6 },{ "LDX", &addr::LDX, &am::IMM, 2 },{ "???", &addr::XXX, &am::IMP, 6 },{ "LDY", &addr::LDY, &am::ZP0, 3 },{ "LDA", &addr::LDA, &am::ZP0, 3 },{ "LDX", &addr::LDX, &am::ZP0, 3 },{ "???", &addr::XXX, &am::IMP, 3 },{ "TAY", &addr::TAY, &am::IMP, 2 },{ "LDA", &addr::LDA, &am::IMM, 2 },{ "TAX", &addr::TAX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "LDY", &addr::LDY, &am::ABS, 4 },{ "LDA", &addr::LDA, &am::ABS, 4 },{ "LDX", &addr::LDX, &am::ABS, 4 },{ "???", &addr::XXX, &am::IMP, 4 },
		{ "BCS", &addr::BCS, &am::REL, 2 },{ "LDA", &addr::LDA, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 5 },{ "LDY", &addr::LDY, &am::ZPX, 4 },{ "LDA", &addr::LDA, &am::ZPX, 4 },{ "LDX", &addr::LDX, &am::ZPY, 4 },{ "???", &addr::XXX, &am::IMP, 4 },{ "CLV", &addr::CLV, &am::IMP, 2 },{ "LDA", &addr::LDA, &am::ABY, 4 },{ "TSX", &addr::TSX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 4 },{ "LDY", &addr::LDY, &am::ABX, 4 },{ "LDA", &addr::LDA, &am::ABX, 4 },{ "LDX", &addr::LDX, &am::ABY, 4 },{ "???", &addr::XXX, &am::IMP, 4 },
		{ "CPY", &addr::CPY, &am::IMM, 2 },{ "CMP", &addr::CMP, &am::IZX, 6 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "CPY", &addr::CPY, &am::ZP0, 3 },{ "CMP", &addr::CMP, &am::ZP0, 3 },{ "DEC", &addr::DEC, &am::ZP0, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "INY", &addr::INY, &am::IMP, 2 },{ "CMP", &addr::CMP, &am::IMM, 2 },{ "DEX", &addr::DEX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 2 },{ "CPY", &addr::CPY, &am::ABS, 4 },{ "CMP", &addr::CMP, &am::ABS, 4 },{ "DEC", &addr::DEC, &am::ABS, 6 },{ "???", &addr::XXX, &am::IMP, 6 },
		{ "BNE", &addr::BNE, &am::REL, 2 },{ "CMP", &addr::CMP, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 4 },{ "CMP", &addr::CMP, &am::ZPX, 4 },{ "DEC", &addr::DEC, &am::ZPX, 6 },{ "???", &addr::XXX, &am::IMP, 6 },{ "CLD", &addr::CLD, &am::IMP, 2 },{ "CMP", &addr::CMP, &am::ABY, 4 },{ "NOP", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 7 },{ "???", &addr::NOP, &am::IMP, 4 },{ "CMP", &addr::CMP, &am::ABX, 4 },{ "DEC", &addr::DEC, &am::ABX, 7 },{ "???", &addr::XXX, &am::IMP, 7 },
		{ "CPX", &addr::CPX, &am::IMM, 2 },{ "SBC", &addr::SBC, &am::IZX, 6 },{ "???", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "CPX", &addr::CPX, &am::ZP0, 3 },{ "SBC", &addr::SBC, &am::ZP0, 3 },{ "INC", &addr::INC, &am::ZP0, 5 },{ "???", &addr::XXX, &am::IMP, 5 },{ "INX", &addr::INX, &am::IMP, 2 },{ "SBC", &addr::SBC, &am::IMM, 2 },{ "NOP", &addr::NOP, &am::IMP, 2 },{ "???", &addr::SBC, &am::IMM, 2 },{ "CPX", &addr::CPX, &am::ABS, 4 },{ "SBC", &addr::SBC, &am::ABS, 4 },{ "INC", &addr::INC, &am::ABS, 6 },{ "???", &addr::XXX, &am::IMP, 6 },
		{ "BEQ", &addr::BEQ, &am::REL, 2 },{ "SBC", &addr::SBC, &am::IZY, 5 },{ "???", &addr::XXX, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 8 },{ "???", &addr::NOP, &am::IMP, 4 },{ "SBC", &addr::SBC, &am::ZPX, 4 },{ "INC", &addr::INC, &am::ZPX, 6 },{ "???", &addr::XXX, &am::IMP, 6 },{ "SED", &addr::SED, &am::IMP, 2 },{ "SBC", &addr::SBC, &am::ABY, 4 },{ "NOP", &addr::NOP, &am::IMP, 2 },{ "???", &addr::XXX, &am::IMP, 7 },{ "???", &addr::NOP, &am::IMP, 4 },{ "SBC", &addr::SBC, &am::ABX, 4 },{ "INC", &addr::INC, &am::ABX, 7 },{ "???", &addr::XXX, &am::IMP, 7 },
    };
}

R2A03::~R2A03()
{

}

uint8_t R2A03::read(uint16_t addr)
{
    return bus->read(addr, false);
}

void R2A03::write(uint16_t addr, uint8_t data)
{
    bus->write(addr, data);
}

uint8_t R2A03::fetchByte()
{
    return read(program_counter++);
}

void R2A03::clock()
{
    if (cycles == 0)
    {
        opcode = fetchByte();

        const INSTRUCTION& instruction = lookup[opcode];
        cycles = instruction.cycles;

        // O modo de endereçamento consome os bytes de operando e diz onde está o dado
        AddressingResult resolved = instruction.addrmode->resolve(*this);
        operand = resolved.operand;

        // A operação devolve 1 se aceita o ciclo extra por cruzamento de página
        uint8_t accepts_extra_cycle = (this->*instruction.operate)();

        if (resolved.pageCrossed && accepts_extra_cycle)
            cycles++;
    }

    cycles--;
}

uint8_t R2A03::GetFlag(FLAGS f)
{
    return ((status_register & f) > 0) ? 1 : 0;
}

void R2A03::SetFlag(FLAGS f, bool v)
{
    if (v)
        status_register |= f;
    else
        status_register &= ~f;
}

// Instruções

uint8_t R2A03::AND()
{
    uint8_t fetched = operand.read();
    accumulator = accumulator & fetched;
    SetFlag(Z, accumulator == 0x00);
    SetFlag(N, accumulator & 0x80);
    return 1;
}

uint8_t R2A03::BCS()
{
    if(GetFlag(C) == 1)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BCC()
{
    if(GetFlag(C) == 0)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BEQ()
{
    if(GetFlag(Z) == 1)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BMI()
{
    if(GetFlag(N) == 1)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BNE()
{
    if(GetFlag(Z) == 0)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BPL()
{
    if(GetFlag(N) == 0)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BVC()
{
    if(GetFlag(V) == 0)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::BVS()
{
    if(GetFlag(V) == 1)
    {
        cycles++;
        uint16_t target = operand.address();

        if ((target & 0xFF00) != (program_counter & 0xFF00))
            cycles++;

        program_counter = target;
    }
    return 0;
}

uint8_t R2A03::CLC()
{
    SetFlag(C, false);
    return 0;
}

uint8_t R2A03::CLD()
{
    SetFlag(D, false);
    return 0;
}

uint8_t R2A03::CLI()
{
    SetFlag(I, false);
    return 0;
}

uint8_t R2A03::CLV()
{
    SetFlag(V, false);
    return 0;
}
uint8_t R2A03::ADC()
{
    uint8_t fetched = operand.read();
    uint16_t temp = (uint16_t)accumulator + (uint16_t)fetched + (uint16_t)GetFlag(C);
    SetFlag(C, temp > 255);
    SetFlag(Z, (temp & 0x00FF) == 0); // Setada se o resultado é 0
    SetFlag(N, temp & 0x80); // Setada no MSB do resultado
    SetFlag(V, (~((uint16_t)accumulator ^ (uint16_t)fetched & (uint16_t)accumulator ^ (uint16_t)temp)) & 0x0080);
    accumulator = temp & 0x00FF; // Carrega o resultado no acumulador ( OITO BITS )
    return 1;
}

uint8_t R2A03::SBC() // 16bits para incluir o carry out
{
    uint8_t fetched = operand.read();
    uint16_t value = ((uint16_t)fetched) ^ 0x00FF; // Apenas inverte os 8bits de baixo com uma operação XOR
    uint16_t temp = (uint16_t)accumulator + (uint16_t)fetched + (uint16_t)GetFlag(C);
    SetFlag(C, temp > 255);
    SetFlag(Z, (temp & 0x00FF) == 0);
    SetFlag(N, temp & 0x80);
    SetFlag(V, (~((uint16_t)accumulator ^ (uint16_t)fetched & (uint16_t)accumulator ^ (uint16_t)temp)) & 0x0080);
    accumulator = temp & 0x00FF;
    return 1;
}

uint8_t R2A03::PHA() // Pusha o Acumulador na stack
{
    write(0x0100 + stack_pointer, accumulator);
    stack_pointer--;
    return 0;
}

uint8_t R2A03::PLA() // Pop!
{
    stack_pointer++;
    accumulator = read(0x0100 + stack_pointer);
    SetFlag(Z, accumulator == 0x00);
    SetFlag(N, accumulator & 0x80);
    return 0;
}

uint8_t R2A03::PHP()
{
	write(0x0100 + stack_pointer, status_register | B | U);
	SetFlag(B, 0);
	SetFlag(U, 0);
	stack_pointer--;
	return 0;
}

uint8_t R2A03::PLP()
{
	stack_pointer++;
	status_register = read(0x0100 + stack_pointer);
	SetFlag(U, 1);
	return 0;
}

uint8_t R2A03::LDA()
{
	uint8_t fetched = operand.read();
	accumulator = fetched;
	SetFlag(Z, accumulator == 0x00);
	SetFlag(N, accumulator & 0x80);
	return 1;
}

uint8_t R2A03::LDX()
{
	uint8_t fetched = operand.read();
	x_register = fetched;
	SetFlag(Z, x_register == 0x00);
	SetFlag(N, x_register & 0x80);
	return 1;
}

uint8_t R2A03::LDY()
{
	uint8_t fetched = operand.read();
	y_register = fetched;
	SetFlag(Z, y_register == 0x00);
	SetFlag(N, y_register & 0x80);
	return 1;
}

uint8_t R2A03::LSR()
{
	uint8_t fetched = operand.read();
	SetFlag(C, fetched & 0x0001);
	uint16_t temp = fetched >> 1;	
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	operand.write(temp & 0x00FF);
	return 0;
}

uint8_t R2A03::STA()
{
	operand.write(accumulator);
	return 0;
}

uint8_t R2A03::STX()
{
	operand.write(x_register);
	return 0;
}

uint8_t R2A03::STY()
{
	operand.write(y_register);
	return 0;
}

uint8_t R2A03::ASL()
{
	uint8_t fetched = operand.read();
	uint16_t temp = (uint16_t)fetched << 1;
	SetFlag(C, (temp & 0xFF00) > 0);
	SetFlag(Z, (temp & 0x00FF) == 0x00);
	SetFlag(N, temp & 0x80);
	operand.write(temp & 0x00FF);
	return 0;
}

uint8_t R2A03::BIT()
{
	uint8_t fetched = operand.read();
	uint16_t temp = accumulator & fetched;
	SetFlag(Z, (temp & 0x00FF) == 0x00);
	SetFlag(N, fetched & (1 << 7));
	SetFlag(V, fetched & (1 << 6));
	return 0;
}

uint8_t R2A03::EOR()
{
	uint8_t fetched = operand.read();
	accumulator = accumulator ^ fetched;	
	SetFlag(Z, accumulator == 0x00);
	SetFlag(N, accumulator & 0x80);
	return 1;
}

uint8_t R2A03::ORA()
{
	uint8_t fetched = operand.read();
	accumulator = accumulator | fetched;
	SetFlag(Z, accumulator == 0x00);
	SetFlag(N, accumulator & 0x80);
	return 1;
}

uint8_t R2A03::ROL()
{
	uint8_t fetched = operand.read();
	uint16_t temp = (uint16_t)(fetched << 1) | GetFlag(C);
	SetFlag(C, temp & 0xFF00);
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	operand.write(temp & 0x00FF);
	return 0;
}

uint8_t R2A03::ROR()
{
	uint8_t fetched = operand.read();
	uint16_t temp = (uint16_t)(GetFlag(C) << 7) | (fetched >> 1);
	SetFlag(C, fetched & 0x01);
	SetFlag(Z, (temp & 0x00FF) == 0x00);
	SetFlag(N, temp & 0x0080);
	operand.write(temp & 0x00FF);
	return 0;
}

uint8_t R2A03::CMP()
{
	uint8_t fetched = operand.read();
	uint16_t temp = (uint16_t)accumulator - (uint16_t)fetched;
	SetFlag(C, accumulator >= fetched);
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	return 1;
}

uint8_t R2A03::CPX()
{
	uint8_t fetched = operand.read();
	uint16_t temp = (uint16_t)x_register - (uint16_t)fetched;
	SetFlag(C, x_register >= fetched);
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	return 0;
}

uint8_t R2A03::CPY()
{
	uint8_t fetched = operand.read();
	uint16_t temp = (uint16_t)y_register - (uint16_t)fetched;
	SetFlag(C, y_register >= fetched);
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	return 0;
}

uint8_t R2A03::DEC()
{
	uint8_t fetched = operand.read();
	uint16_t temp = fetched - 1;
	operand.write(temp & 0x00FF);
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	return 0;
}

uint8_t R2A03::DEX()
{
	x_register--;
	SetFlag(Z, x_register == 0x00);
	SetFlag(N, x_register & 0x80);
	return 0;
}

uint8_t R2A03::DEY()
{
	y_register--;
	SetFlag(Z, y_register == 0x00);
	SetFlag(N, y_register & 0x80);
	return 0;
}

uint8_t R2A03::INC()
{
	uint8_t fetched = operand.read();
	uint16_t temp = fetched + 1;
	operand.write(temp & 0x00FF);
	SetFlag(Z, (temp & 0x00FF) == 0x0000);
	SetFlag(N, temp & 0x0080);
	return 0;
}

uint8_t R2A03::INX()
{
	x_register++;
	SetFlag(Z, x_register == 0x00);
	SetFlag(N, x_register & 0x80);
	return 0;
}

uint8_t R2A03::INY()
{
	y_register++;
	SetFlag(Z, y_register == 0x00);
	SetFlag(N, y_register & 0x80);
	return 0;
}

uint8_t R2A03::TAX()
{
	x_register = accumulator;
	SetFlag(Z, x_register == 0x00);
	SetFlag(N, x_register & 0x80);
	return 0;
}

uint8_t R2A03::TAY()
{
	y_register = accumulator;
	SetFlag(Z, y_register == 0x00);
	SetFlag(N, y_register & 0x80);
	return 0;
}

uint8_t R2A03::TSX()
{
	x_register = stack_pointer;
	SetFlag(Z, x_register == 0x00);
	SetFlag(N, x_register & 0x80);
	return 0;
}

uint8_t R2A03::TXA()
{
	accumulator = x_register;
	SetFlag(Z, accumulator == 0x00);
	SetFlag(N, accumulator & 0x80);
	return 0;
}

uint8_t R2A03::TXS()
{
	stack_pointer = x_register;
	return 0;
}

uint8_t R2A03::TYA()
{
	accumulator = y_register;
	SetFlag(Z, accumulator == 0x00);
	SetFlag(N, accumulator & 0x80);
	return 0;
}

uint8_t R2A03::SEC()
{
	SetFlag(C, true);
	return 0;
}

uint8_t R2A03::SED()
{
	SetFlag(D, true);
	return 0;
}

uint8_t R2A03::SEI()
{
	SetFlag(I, true);
	return 0;
}

uint8_t R2A03::BRK()
{
	program_counter++;
	
	SetFlag(I, 1);
	write(0x0100 + stack_pointer, (program_counter >> 8) & 0x00FF);
	stack_pointer--;
	write(0x0100 + stack_pointer, program_counter & 0x00FF);
	stack_pointer--;

	SetFlag(B, 1);
	write(0x0100 + stack_pointer, status_register);
	stack_pointer--;
	SetFlag(B, 0);

	program_counter = (uint16_t)read(0xFFFE) | ((uint16_t)read(0xFFFF) << 8);
	return 0;
}

uint8_t R2A03::JMP()
{
	program_counter = operand.address();
	return 0;
}

uint8_t R2A03::JSR()
{
	program_counter--;

	write(0x0100 + stack_pointer, (program_counter >> 8) & 0x00FF);
	stack_pointer--;
	write(0x0100 + stack_pointer, program_counter & 0x00FF);
	stack_pointer--;

	program_counter = operand.address();
	return 0;
}

uint8_t R2A03::NOP()
{
	switch (opcode) {
	case 0x1C:
	case 0x3C:
	case 0x5C:
	case 0x7C:
	case 0xDC:
	case 0xFC:
		return 1;
		break;
	}
	return 0;
}

uint8_t R2A03::RTS()
{
	stack_pointer++;
	program_counter = (uint16_t)read(0x0100 + stack_pointer);
	stack_pointer++;
	program_counter |= (uint16_t)read(0x0100 + stack_pointer) << 8;
	
	program_counter++;
	return 0;
}

uint8_t R2A03::XXX()
{
	return 0;
}

void R2A03::reset()
{
    accumulator     = 0;
    x_register      = 0;
    y_register      = 0;
    stack_pointer   = 0xFD;
    status_register = 0x00 | U;

    uint16_t vector = 0xFFFC;
    uint16_t low_byte = read(vector + 0);
    uint16_t high_byte = read(vector + 1);

    program_counter = (high_byte << 8) | low_byte;

    operand = Operand::implied();

    cycles = 8;
}

void R2A03::interrupt_request()
{
    if (GetFlag(I) == 0)
    {
        write(0x0100 + stack_pointer, (program_counter >> 8) & 0x00FF);
        stack_pointer--;
        write(0x0100 + stack_pointer, program_counter & 0x00FF);
        stack_pointer--;

        SetFlag(B,0);
        SetFlag(U,1);
        SetFlag(I,1);
        write(0x0100 + stack_pointer, status_register);
        stack_pointer--;

        uint16_t vector = 0xFFFE;
        uint16_t low_byte = read(vector + 0);
        uint16_t high_byte = read(vector + 1);
        program_counter = (high_byte << 8) | low_byte;

        cycles = 7;
    } 
}

void R2A03::n_maskable_interrupt()
{
    write(0x0100 + stack_pointer, (program_counter >> 8) & 0x00FF);
    stack_pointer--;
    write(0x0100 + stack_pointer, program_counter & 0x00FF);
    stack_pointer--;

    SetFlag(B,0);
    SetFlag(U,1);
    SetFlag(I,1);
    write(0x0100 + stack_pointer, status_register);
    stack_pointer--;

    uint16_t vector = 0xFFFA;
    uint16_t low_byte = read(vector + 0);
    uint16_t high_byte = read(vector + 1);
    program_counter = (high_byte << 8) | low_byte;

    cycles=8;
}

uint8_t R2A03::RTI()
{
    stack_pointer++;
    status_register = read(0x0100 + stack_pointer);
    status_register &= ~B;
    status_register &= ~U;

    stack_pointer++;
    program_counter = (uint16_t)read(0x0100 + stack_pointer);
    stack_pointer++;
    program_counter |= (uint16_t)read(0x0100 + stack_pointer) << 8;
    return 0;
}

bool R2A03::complete()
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

        uint8_t opcode = bus->read(addr, true); addr++; // Mostra o mnemônico da instrução
        const AddressingMode& mode = *lookup[opcode].addrmode;

        // Lê os bytes de operando (little endian); quantos são é o modo quem diz
        uint16_t operand_bytes = 0x0000;
        for (uint8_t i = 0; i < mode.operandSize(); i++, addr++)
            operand_bytes |= (uint16_t)bus->read(addr, true) << (8 * i);

        sInst += lookup[opcode].name + " " + mode.format(operand_bytes, addr) + " {" + mode.name() + "}";

        mapLines[line_addr] = sInst;
    }

    return mapLines;
}