#include "bus.h"

Bus::Bus()
{
    for (auto &i : ram) i = 0x00; // Limpa o "lixo"

    cpu.ConnectBus(this); // Conecta CPU no barramento
}

Bus::~Bus()
{

}

void Bus::write(uint16_t addr, uint8_t data)
{
    if (addr >= 0x0000 && addr <= 0xFFFF)
        ram [addr] = data;
}

uint8_t Bus::read(uint16_t addr, bool bReadOnly)
{
    if (addr >= 0x0000 && addr <= 0xFFFF)
        return ram[addr];

    return 0x00;    
}