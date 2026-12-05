#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/bus/bus.h"
#include "core/cartridge/CartridgePort.h"
#include "core/ppu/FrameBuffer.h"
#include "core/input/InputDevice.h"

// Fachada do núcleo: único ponto de contato dos frontends (PGE, Qt, ...)
// com o NES. Os componentes internos ficam acessíveis apenas para leitura.
class NesSystem
{
    public: // Cartucho
        // Devolve false e preenche "error" (se fornecido) quando o arquivo é inválido
        bool loadCartridge(const std::string& path, std::string* error = nullptr);
        static std::string describe(CartridgePort::Status status, uint16_t mapperId);
        bool hasCartridge() const { return cart != nullptr; }
        const CartridgePort* cartridge() const { return cart.get(); }

    public: // Entrada: o frontend cria o dispositivo e o liga a uma porta (0 ou 1)
        void connectInput(uint8_t port, const std::shared_ptr<InputDevice>& device)
        {
            bus.connectInput(port, device);
        }

    public: // Áudio: PCM 16 bits mono na taxa escolhida pelo frontend
        void   setAudioSampleRate(uint32_t hz)       { bus.getApu().audio().setSampleRate(hz); }
        size_t drainAudio(std::vector<int16_t>& out) { return bus.getApu().audio().drain(out); }

    public: // Execução
        void reset();
        void clock();               // Um ciclo da PPU
        void runFrame();            // Até a PPU completar um quadro
        void stepInstruction();     // Até a CPU iniciar a próxima instrução

    public: // Saída e estado (somente leitura)
        const FrameBuffer& frame() const { return bus.getPpu().getScreen(); }
        const R2A03&       cpu() const   { return bus.getCpu(); }
        const R2C02&       ppu() const   { return bus.getPpu(); }
        uint32_t           clockCount() const { return bus.getSystemClockCounter(); }

    public: // Depuração
        uint8_t peek(uint16_t addr) { return bus.cpuRead(addr, true); }
        std::map<uint16_t, std::string> disassemble(uint16_t start, uint16_t stop);

    private:
        Bus bus;
        std::shared_ptr<CartridgePort> cart;
};
