#include "core/system/NesSystem.h"

bool NesSystem::loadCartridge(const std::string& path, std::string* error)
{
    auto candidate = std::make_shared<CartridgePort>(path);
    if (!candidate->isValid())
    {
        if (error)
            *error = "não foi possível carregar '" + path + "': arquivo ausente, .nes inválido "
                     "ou mapper não suportado (mapper " + std::to_string(candidate->mapperId()) + ")";
        return false;
    }

    cart = candidate;
    bus.insertCartridge(cart);
    reset();
    return true;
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
