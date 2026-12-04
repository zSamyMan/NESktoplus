#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <map>

#include "CpuContext.h"
#include "AddressingMode.h"
#include "Operand.h"

class Bus;

class R2A03 : public CpuContext
{
    public:
        R2A03();
        ~R2A03();

    public:
        enum FLAGS
        {
            C = (1 << 0), // CARRY
            Z = (1 << 1), // ZERO
            I = (1 << 2), // DISABLE INTERRUPT
            D = (1 << 3), // MODO DECIMAL ( Não utilizado pelo R2A03 )
            B = (1 << 4), // BREAK
            U = (1 << 5), // UNUSED
            V = (1 << 6), // OVERFLOW
            N = (1 << 7), // NEGATIVO
        };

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
        uint8_t  getY() const override          { return y_register; }

    private: //OPCODES
        uint8_t ADC();  uint8_t AND();  uint8_t ASL();  uint8_t BCC();
        uint8_t BCS();  uint8_t BEQ();  uint8_t BIT();  uint8_t BMI();
        uint8_t BNE();  uint8_t BPL();  uint8_t BRK();  uint8_t BVC();
        uint8_t BVS();  uint8_t CLC();  uint8_t CLD();  uint8_t CLI();
        uint8_t CLV();  uint8_t CMP();  uint8_t CPX();  uint8_t CPY();
        uint8_t DEC();  uint8_t DEX();  uint8_t DEY();  uint8_t EOR();
        uint8_t INC();  uint8_t INX();  uint8_t INY();  uint8_t JMP();
        uint8_t JSR();  uint8_t LDA();  uint8_t LDX();  uint8_t LDY();
        uint8_t LSR();  uint8_t NOP();  uint8_t ORA();  uint8_t PHA();
        uint8_t PHP();  uint8_t PLA();  uint8_t PLP();  uint8_t ROL();
        uint8_t ROR();  uint8_t RTI();  uint8_t RTS();  uint8_t SBC();
        uint8_t SEC();  uint8_t SED();  uint8_t SEI();  uint8_t STA();
        uint8_t STX();  uint8_t STY();  uint8_t TAX();  uint8_t TAY();
        uint8_t TSX();  uint8_t TXA();  uint8_t TXS();  uint8_t TYA();

        uint8_t XXX();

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

        // Operando da instrução em execução, resolvido pelo modo de endereçamento
        Operand operand;

        uint8_t GetFlag(FLAGS f);
        void    SetFlag(FLAGS f, bool v);

        struct INSTRUCTION
        {
            std::string name;
            uint8_t(R2A03::*operate)(void)  = nullptr;
            const AddressingMode* addrmode  = nullptr;
            uint8_t cycles = 0;
        };
        
        std::vector<INSTRUCTION> lookup;
};