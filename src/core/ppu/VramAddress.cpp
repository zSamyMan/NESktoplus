#include "core/ppu/VramAddress.h"

// Ao passar da coluna 31, muda para a nametable vizinha na horizontal
void VramAddress::incrementCoarseX()
{
    if (coarseX() == 31)
    {
        setCoarseX(0);
        setNametableX(~nametableX());
    }
    else
        setCoarseX(coarseX() + 1);
}

// Avança uma linha de pixel; ao fim do tile, avança uma linha de tiles.
// A linha 29 é a última visível: dali passa para a nametable de baixo.
// As linhas 30-31 (área de atributos) voltam a 0 sem trocar de nametable.
void VramAddress::incrementY()
{
    if (fineY() < 7)
    {
        setFineY(fineY() + 1);
        return;
    }

    setFineY(0);

    if (coarseY() == 29)
    {
        setCoarseY(0);
        setNametableY(~nametableY());
    }
    else if (coarseY() == 31)
        setCoarseY(0);
    else
        setCoarseY(coarseY() + 1);
}

void VramAddress::copyHorizontal(const VramAddress& source)
{
    setCoarseX(source.coarseX());
    setNametableX(source.nametableX());
}

void VramAddress::copyVertical(const VramAddress& source)
{
    setCoarseY(source.coarseY());
    setNametableY(source.nametableY());
    setFineY(source.fineY());
}

uint16_t VramAddress::tileAddress() const
{
    return 0x2000 | (reg & 0x0FFF);
}

// Cada byte de atributo cobre um bloco de 4x4 tiles
uint16_t VramAddress::attributeAddress() const
{
    return 0x23C0 | (nametableY() << 11) | (nametableX() << 10)
                  | ((coarseY() >> 2) << 3) | (coarseX() >> 2);
}
