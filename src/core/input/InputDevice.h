#pragma once
#include <cstdint>

// Contrato de um periférico ligado a uma porta de controle ($4016/$4017)
class InputDevice
{
    public:
        virtual ~InputDevice() = default;

        virtual void    strobe(bool active) = 0;    // Bit 0 escrito em $4016
        virtual uint8_t read() = 0;                 // Leitura da porta (bits 0-4)
        virtual uint8_t peek() const = 0;           // Mesma leitura, sem efeitos colaterais
};
