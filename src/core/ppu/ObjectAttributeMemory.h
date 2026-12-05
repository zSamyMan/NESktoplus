#pragma once
#include <array>
#include <cstdint>

// Os 4 bytes que descrevem um sprite na OAM
struct SpriteEntry
{
    uint8_t y         = 0xFF;  // Linha do topo menos 1
    uint8_t tileId    = 0xFF;
    uint8_t attribute = 0xFF;  // VHP000PP: inversões, prioridade e paleta
    uint8_t x         = 0xFF;

    uint8_t palette() const          { return attribute & 0x03; }
    bool    behindBackground() const { return attribute & 0x20; }
    bool    flipHorizontal() const   { return attribute & 0x40; }
    bool    flipVertical() const     { return attribute & 0x80; }
};

// OAM: 256 bytes com os atributos dos 64 sprites
class ObjectAttributeMemory
{
    public:
        static constexpr uint8_t SPRITE_COUNT = 64;

        ObjectAttributeMemory() { fill(0xFF); }

        uint8_t read(uint8_t addr) const { return bytes[addr]; }
        void    write(uint8_t addr, uint8_t data);
        void    fill(uint8_t value)      { bytes.fill(value); }

        SpriteEntry sprite(uint8_t index) const;

    private:
        std::array<uint8_t, 256> bytes;
};
