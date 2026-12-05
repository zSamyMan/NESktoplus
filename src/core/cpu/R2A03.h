#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <map>

#include "core/cpu/CpuContext.h"
#include "core/cpu/Instruction.h"

class Bus;

// FLAGS (C, Z, I, D, B, U, V, N) é herdado de CpuContext.
//
// Encapsulamento: os getters de CpuContext são públicos aqui, para que o
// debugger possa inspecionar a CPU. Já os setters, a pilha e o acesso ao
// barramento são sobrescritos como PRIVADOS: quem tem um R2A03& não consegue
// alterar o estado diretamente. Só as instruções, que recebem um CpuContext&,
// têm acesso a essas operações, porque em C++ o controle de acesso é verificado
// pelo tipo estático da referência.
class R2A03 : public CpuContext
{
    public:
        R2A03();
        ~R2A03();

        void connectBus(Bus* bus) { this->bus = bus; }

        // Controle da execução
        void clock();
        void reset();
        void interrupt_request();
        void n_maskable_interrupt();
        bool complete() const;

        std::map<uint16_t, std::string> disassemble(uint16_t nStart, uint16_t nStop);

    public: // Leitura do estado (parte pública do contrato CpuContext)
        uint16_t getPC() const override     { return program_counter; }
        uint8_t  getA() const override      { return accumulator; }
        uint8_t  getX() const override      { return x_register; }
        uint8_t  getY() const override      { return y_register; }
        uint8_t  getSP() const override     { return stack_pointer; }
        uint8_t  getStatus() const override { return status_register; }
        bool     getFlag(FLAGS flag) const override;

        uint8_t  getRemainingCycles() const { return cycles; }

    private: // Escrita do estado: acessível apenas através de CpuContext&
        uint8_t  read(uint16_t addr) override;
        void     write(uint16_t addr, uint8_t data) override;
        uint8_t  fetchByte() override;

        void     setPC(uint16_t value) override     { program_counter = value; }
        void     setA(uint8_t value) override       { accumulator = value; }
        void     setX(uint8_t value) override       { x_register = value; }
        void     setY(uint8_t value) override       { y_register = value; }
        void     setSP(uint8_t value) override      { stack_pointer = value; }
        void     setStatus(uint8_t value) override  { status_register = value; }
        void     setFlag(FLAGS flag, bool value) override;

        void     push(uint8_t value) override;
        uint8_t  pop() override;

        void     addCycles(uint8_t count) override;

    private:
        void     serviceInterrupt(uint16_t vector, uint8_t cost);
        uint16_t readVector(uint16_t vector);

    private:
        // Registradores
        uint8_t  accumulator     = 0x00;
        uint8_t  x_register      = 0x00;
        uint8_t  y_register      = 0x00;
        uint8_t  stack_pointer   = 0x00;
        uint16_t program_counter = 0x0000;
        uint8_t  status_register = 0x00;

        uint8_t  cycles = 0;    // Ciclos restantes da instrução em andamento

        Bus* bus = nullptr;

        std::vector<Instruction> lookup;
};
