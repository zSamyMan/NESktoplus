#include "core/cpu/Instruction.h"
#include "core/cpu/AddressingMode.h"
#include "core/cpu/OperationAbstract.h"

Instruction::Instruction(const char* name, const Operation& operation,
                         const AddressingMode& mode, uint8_t cycles)
    : name_(name), operation_(&operation), mode_(&mode), cycles_(cycles)
{
}

uint8_t Instruction::execute(CpuContext& cpu) const
{
    // O modo consome os bytes de operando e diz onde está o dado...
    AddressingResult resolved = mode_->resolve(cpu);

    // ...e a operação age sobre ele
    bool accepts_extra_cycle = operation_->execute(cpu, resolved.operand);

    return cycles_ + ((resolved.pageCrossed && accepts_extra_cycle) ? 1 : 0);
}
