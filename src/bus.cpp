#include "bus.h"

Bus::Bus()
{
    ram.fill(0x00); // Limpa o "lixo"

    cpu.connectBus(this); // Conecta CPU no barramento
}

Bus::~Bus()
{

}

// Os 64 KB da RAM cobrem todo o espaço de endereçamento de 16 bits,
// então qualquer endereço é válido por enquanto
void Bus::write(uint16_t addr, uint8_t data)
{
    ram[addr] = data;
}

uint8_t Bus::read(uint16_t addr, bool /* bReadOnly */) const
{
    return ram[addr];
}
