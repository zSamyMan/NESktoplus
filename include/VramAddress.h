#pragma once
#include <cstdint>

// Registrador de 15 bits da PPU que serve ao mesmo tempo de endereço de VRAM
// e de posição de scroll:
//
//   yyy N N YYYYY XXXXX
//   |   | | |     +----- coarse X  (coluna do tile, 0-31)
//   |   | | +----------- coarse Y  (linha do tile, 0-29)
//   |   | +------------- nametable X
//   |   +--------------- nametable Y
//   +------------------- fine Y    (linha dentro do tile, 0-7)
class VramAddress
{
    public:
        uint16_t value() const           { return reg; }
        void     setValue(uint16_t value) { reg = value & 0x7FFF; }
        void     increment(uint16_t amount) { setValue(reg + amount); }

        uint8_t coarseX() const    { return field(COARSE_X); }
        uint8_t coarseY() const    { return field(COARSE_Y); }
        uint8_t nametableX() const { return field(NAMETABLE_X); }
        uint8_t nametableY() const { return field(NAMETABLE_Y); }
        uint8_t fineY() const      { return field(FINE_Y); }

        void setCoarseX(uint8_t value)    { setField(COARSE_X, value); }
        void setCoarseY(uint8_t value)    { setField(COARSE_Y, value); }
        void setNametableX(uint8_t value) { setField(NAMETABLE_X, value); }
        void setNametableY(uint8_t value) { setField(NAMETABLE_Y, value); }
        void setFineY(uint8_t value)      { setField(FINE_Y, value); }

        // Avanços feitos durante a renderização
        void incrementCoarseX();
        void incrementY();

        // Cópias do registrador temporário (t) no início de cada linha/quadro
        void copyHorizontal(const VramAddress& source);
        void copyVertical(const VramAddress& source);

        // Endereços do tile atual e do seu byte de atributo
        uint16_t tileAddress() const;
        uint16_t attributeAddress() const;

    private:
        struct Field { uint8_t shift; uint16_t mask; };

        static constexpr Field COARSE_X    = {  0, 0x1F };
        static constexpr Field COARSE_Y    = {  5, 0x1F };
        static constexpr Field NAMETABLE_X = { 10, 0x01 };
        static constexpr Field NAMETABLE_Y = { 11, 0x01 };
        static constexpr Field FINE_Y      = { 12, 0x07 };

        uint8_t field(Field f) const { return (reg >> f.shift) & f.mask; }
        void    setField(Field f, uint8_t value)
        {
            reg = (reg & ~(f.mask << f.shift)) | ((value & f.mask) << f.shift);
        }

        uint16_t reg = 0x0000;
};
