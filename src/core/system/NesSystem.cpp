#include "core/system/NesSystem.h"

bool NesSystem::loadCartridge(const std::string& path, std::string* error)
{
    auto candidate = std::make_shared<CartridgePort>(path);
    if (!candidate->isValid())
    {
        if (error)
            *error = describe(candidate->status(), candidate->mapperId());
        return false;
    }

    cart = candidate;
    bus.insertCartridge(cart);
    reset();
    return true;
}

std::string NesSystem::describe(CartridgePort::Status status, uint16_t mapperId)
{
    switch (status)
    {
        case CartridgePort::Status::Ok:                return "cartucho válido";
        case CartridgePort::Status::FileNotFound:      return "arquivo não encontrado";
        case CartridgePort::Status::NotNesFile:        return "não é um arquivo .nes (iNES)";
        case CartridgePort::Status::Corrupted:         return "arquivo corrompido ou incompleto";
        case CartridgePort::Status::UnsupportedMapper:
            return "mapper " + std::to_string(mapperId) + " ainda não suportado";
    }
    return "erro desconhecido";
}

void NesSystem::reset()
{
    bus.reset();
}

void NesSystem::clock()
{
    bus.clock();
}

void NesSystem::runFrame()
{
    if (!cart) return;
    do { bus.clock(); } while (!bus.getPpu().isFrameComplete());
    bus.getPpu().setFrameComplete(false);
}

void NesSystem::stepInstruction()
{
    if (!cart) return;
    do { bus.clock(); } while (!bus.getCpu().complete());
    do { bus.clock(); } while (bus.getCpu().complete());
}

std::map<uint16_t, std::string> NesSystem::disassemble(uint16_t start, uint16_t stop)
{
    return bus.getCpu().disassemble(start, stop);
}
