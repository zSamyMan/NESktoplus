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
//   $4000-$4013  APU (somente escrita)
//   $4014        OAM DMA (somente escrita)
//   $4015        APU: habilita canais / status
//   $4016        escrita: strobe dos controles; leitura: porta 1
//   $4017        escrita: frame counter da APU; leitura: porta 2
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
    else if (addr <= 0x4015 || addr == 0x4017)
    {
        apu.cpuWrite(addr, data);
    }
    else if (addr == 0x4016)
    {
        for (auto& device : inputs)
            if (device) device->strobe(data & 0x01);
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
    else if (addr == 0x4015)
    {
        data = apu.cpuRead(addr, bReadOnly);
    }
    else if (addr == 0x4016 || addr == 0x4017)
    {
        data = readInput(addr & 0x0001, bReadOnly);
    }

    return data;
}

// Bits 5-7 não são ligados à porta: ficam com o resto do endereço ($40)
uint8_t Bus::readInput(uint8_t port, bool bReadOnly)
{
    const std::shared_ptr<InputDevice>& device = inputs[port];
    uint8_t bits = !device ? 0x00 : (bReadOnly ? device->peek() : device->read());
    return 0x40 | (bits & 0x1F);
}

void Bus::connectInput(uint8_t port, const std::shared_ptr<InputDevice>& device)
{
    if (port < INPUT_PORTS)
        inputs[port] = device;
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
    apu.reset();
    dma.reset();
    dmcStall = 0;
    systemClockCounter = 0;
}

// A PPU roda 3 vezes mais rápido que a CPU no NES (NTSC)
void Bus::clock()
{
    ppu.clock();

    // Durante o DMA, os ciclos da CPU são usados pela transferência.
    // A leitura de amostra do DMC também segura a CPU (aqui, sempre 4 ciclos).
    // A IRQ da APU (nível) é atendida entre instruções.
    if (systemClockCounter % 3 == 0)
    {
        apu.clock();

        if (apu.dmcNeedsSample())
        {
            apu.dmcLoadSample(cpuRead(apu.dmcSampleAddress()));
            dmcStall = DMC_STALL_CYCLES;
        }

        if (dma.isActive())
            dmaCycle();
        else if (dmcStall > 0)
            dmcStall--;
        else
        {
            if (cpu.complete() && apu.irq())
                cpu.interrupt_request();
            cpu.clock();
        }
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
