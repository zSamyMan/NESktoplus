#include "core/bus/bus.h"
#include "core/cartridge/CartridgePort.h"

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
//   $4014        OAM DMA (somente escrita)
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
    else if (addr == 0x4014)
    {
        dma.start(data);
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
    dma.reset();
    systemClockCounter = 0;
}

// A PPU roda 3 vezes mais rápido que a CPU no NES (NTSC)
void Bus::clock()
{
    ppu.clock();

    // Durante o DMA, os ciclos da CPU são usados pela transferência
    if (systemClockCounter % 3 == 0)
    {
        if (dma.isActive())
            dmaCycle();
        else
            cpu.clock();
    }

    // O início do vblank pode pedir uma NMI à CPU
    if (ppu.pollNmi())
        cpu.n_maskable_interrupt();

    systemClockCounter++;
}

// Ciclos pares leem da CPU; ciclos ímpares escrevem na OAM via $2004
void Bus::dmaCycle()
{
    bool oddCycle = (systemClockCounter / 3) % 2 == 1;

    if (dma.isAligning())
        dma.align(oddCycle);
    else if (!oddCycle)
        dma.load(cpuRead(dma.sourceAddress()));
    else
    {
        ppu.cpuWrite(0x0004, dma.data());
        dma.next();
    }
}
