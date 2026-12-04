#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <map>

#include "CpuContext.h"
#include "Instruction.h"

class Bus;

class R2A03 : public CpuContext
{
    public:
        R2A03();
        ~R2A03();

    public:
        // FLAGS (C, Z, I, D, B, U, V, N) é herdado de CpuContext

        uint8_t accumulator      = 0x00;
        uint8_t x_register       = 0x00;
        uint8_t y_register       = 0x00;
        uint8_t stack_pointer    = 0x00;
        uint16_t program_counter = 0x0000;
        uint8_t status_register  = 0x00;

        void ConnectBus (Bus *n) { bus = n; }

        std::map<uint16_t, std::string> disassemble(uint16_t nStart, uint16_t nStop);

    public: // Implementação do contrato CpuContext
        uint8_t  read(uint16_t addr) override;
        void     write(uint16_t addr, uint8_t data) override;
        uint8_t  fetchByte() override;

        uint16_t getPC() const override         { return program_counter; }
        void     setPC(uint16_t value) override { program_counter = value; }
        uint8_t  getA() const override          { return accumulator; }
        void     setA(uint8_t value) override   { accumulator = value; }
        uint8_t  getX() const override          { return x_register; }
        void     setX(uint8_t value) override   { x_register = value; }
        uint8_t  getY() const override          { return y_register; }
        void     setY(uint8_t value) override   { y_register = value; }
        uint8_t  getSP() const override         { return stack_pointer; }
        void     setSP(uint8_t value) override  { stack_pointer = value; }

        uint8_t  getStatus() const override         { return status_register; }
        void     setStatus(uint8_t value) override  { status_register = value; }
        bool     getFlag(FLAGS flag) const override;
        void     setFlag(FLAGS flag, bool value) override;

        void     push(uint8_t value) override;
        uint8_t  pop() override;

        void     addCycles(uint8_t count) override;

    public:
        void clock();
        void reset();
        void interrupt_request();
        void n_maskable_interrupt();

        bool complete();

        uint8_t  opcode        = 0x00;
        uint8_t  cycles        = 0;

    private:
        Bus *bus = nullptr;

        void     serviceInterrupt(uint16_t vector, uint8_t cost);
        uint16_t readVector(uint16_t vector);

        std::vector<Instruction> lookup;
};
