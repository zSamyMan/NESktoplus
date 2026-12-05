#include "core/cpu/Operand.h"
#include "core/cpu/CpuContext.h"

#include <stdexcept>

Operand::Operand(Kind kind, CpuContext* cpu, uint16_t address)
    : kind_(kind), cpu_(cpu), address_(address)
{
}

Operand::Operand()
    : Operand(Kind::Implied, nullptr, 0x0000)
{
}

Operand Operand::implied()
{
    return Operand();
}

Operand Operand::accumulator(CpuContext& cpu)
{
    return Operand(Kind::Accumulator, &cpu, 0x0000);
}

Operand Operand::memory(CpuContext& cpu, uint16_t address)
{
    return Operand(Kind::Memory, &cpu, address);
}

uint16_t Operand::address() const
{
    if (kind_ != Kind::Memory)
        throw std::logic_error("Operand::address(): operando não está na memória");
    return address_;
}

uint8_t Operand::read() const
{
    switch (kind_)
    {
        case Kind::Accumulator: return cpu_->getA();
        case Kind::Memory:      return cpu_->read(address_);
        case Kind::Implied:     break;
    }
    throw std::logic_error("Operand::read(): instrução implícita não possui operando");
}

void Operand::write(uint8_t value)
{
    switch (kind_)
    {
        case Kind::Accumulator: cpu_->setA(value);            return;
        case Kind::Memory:      cpu_->write(address_, value); return;
        case Kind::Implied:     break;
    }
    throw std::logic_error("Operand::write(): instrução implícita não possui operando");
}
