#include "bus.h"
#include "CartridgePort.h"

Bus::Bus()
{
    cpuRam.fill(0x00); // Limpa o "lixo"

    cpu.connectBus(this); // Conecta CPU no barramento
    ppu.connectBus(this); // Conecta PPU no barramento
}

Bus::~Bus()
{

}

// Mapa de memória da CPU:
//   $0000-$1FFF  2 KB de RAM, espelhados 4 vezes
//   $2000-$3FFF  8 registradores da PPU, espelhados a cada 8 bytes
//   $4020-$FFFF  cartucho (quem decide o que responde é o mapper)
// O cartucho é consultado primeiro: um mapper pode reivindicar qualquer faixa.

void Bus::cpuWrite(uint16_t addr, uint8_t data)
{
    if (cart && cart->cpuWrite(addr, data))
    {
        // Escrita tratada pelo cartucho
    }
    else if (addr <= 0x1FFF)
    {
        cpuRam[addr & 0x07FF] = data;
    }
    else if (addr <= 0x3FFF)
    {
        ppu.cpuWrite(addr & 0x0007, data);
    }
}

uint8_t Bus::cpuRead(uint16_t addr, bool bReadOnly)
{
    uint8_t data = 0x00;

    if (cart && cart->cpuRead(addr, data))
    {
        // Leitura tratada pelo cartucho
    }
    else if (addr <= 0x1FFF)
    {
        data = cpuRam[addr & 0x07FF];
    }
    else if (addr <= 0x3FFF)
    {
        data = ppu.cpuRead(addr & 0x0007, bReadOnly);
    }

    return data;
}

void Bus::insertCartridge(const std::shared_ptr<CartridgePort>& cartridge)
{
    this->cart = cartridge;
    ppu.connectCartridge(cartridge);
}

void Bus::reset()
{
    cpu.reset();
    ppu.reset();
    systemClockCounter = 0;
}

// A PPU roda 3 vezes mais rápido que a CPU no NES (NTSC)
void Bus::clock()
{
    ppu.clock();

    if (systemClockCounter % 3 == 0)
        cpu.clock();

    // O início do vblank pode pedir uma NMI à CPU
    if (ppu.pollNmi())
        cpu.n_maskable_interrupt();

    systemClockCounter++;
}
