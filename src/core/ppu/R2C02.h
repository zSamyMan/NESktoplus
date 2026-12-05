#pragma once
#include <cstdint>
#include <memory>

#include "core/ppu/FrameBuffer.h"
#include "core/ppu/PpuMemory.h"
#include "core/ppu/VramAddress.h"
#include "core/ppu/BackgroundLayer.h"
#include "core/ppu/ObjectAttributeMemory.h"
#include "core/ppu/SpriteEvaluator.h"
#include "core/ppu/SpriteLayer.h"

class Bus;
class CartridgePort;

// Implementa PpuMemory de forma privada: só as camadas de renderização,
// que recebem um PpuMemory&, leem o barramento da PPU por essa interface.
class R2C02 : public PpuMemory
{
    // Só o barramento conecta a PPU, acessa seus registradores e a faz avançar
    friend class Bus;

    public:
        R2C02();
        ~R2C02();

    public: // Depuração: leitura do estado e das imagens geradas
        const FrameBuffer& getScreen() const { return screen; }

        // Desenham em "target": pattern table i (128x128) ou nametable física i (256x240)
        void renderPatternTable(uint8_t i, uint8_t palette, FrameBuffer& target) const;
        void renderNameTable(uint8_t i, FrameBuffer& target) const;

        NesColour getColourFromPaletteRam(uint8_t palette, uint8_t pixel) const;
        uint8_t    peekVram(uint16_t addr) const { return ppuRead(addr); }

        int16_t  getScanline() const      { return scanline; }
        uint16_t getCycle() const         { return cycle; }
        uint8_t  getControl() const       { return control; }
        uint8_t  getMask() const          { return mask; }
        uint8_t  getStatus() const        { return status; }
        uint16_t getVramAddress() const   { return vramAddress.value(); }
        uint16_t getTempAddress() const   { return tempAddress.value(); }
        uint8_t  getFineX() const         { return fineX; }

        const ObjectAttributeMemory& getOam() const { return oam; }
        uint8_t  getOamAddress() const    { return oam_addr; }
        uint8_t  getLineSpriteCount() const { return sprites.lineCount(); }

        bool isFrameComplete() const          { return frame_complete; }
        void setFrameComplete(bool complete)  { frame_complete = complete; }

    private:
        void connectBus(Bus* bus) { this->bus = bus; }
        void connectCartridge(const std::shared_ptr<CartridgePort>& cartridge);

        void reset();
        void clock();

        // Devolve true (uma única vez) se a PPU pediu uma NMI à CPU
        bool pollNmi();

        // Comunicação com o barramento da CPU (registradores $2000-$2007)
        uint8_t cpuRead(uint16_t addr, bool bReadOnly = false);
        void    cpuWrite(uint16_t addr, uint8_t data);

        // Comunicação com o barramento da PPU ($0000-$3FFF)
        uint8_t ppuRead(uint16_t addr) const override;
        void    ppuWrite(uint16_t addr, uint8_t data);

        // Etapas de um ciclo
        void renderingCycle();
        void advance();
        NesColour  composePixel(uint16_t x);      // Prioridade entre camadas + PPUMASK
        NesColour  selectColour(uint16_t x);      // Prioridade entre camadas e sprite 0 hit
        NesColour  applyMask(NesColour colour) const;
        void       spriteCycle();

        bool     renderingEnabled() const;
        uint16_t backgroundPatternBase() const;
        uint16_t spritePatternBase() const;
        uint8_t  spriteHeight() const;
        bool     showBackgroundAt(uint16_t x) const;
        bool     showSpritesAt(uint16_t x) const;
        uint8_t  vramIncrement() const;

        // Tradução de endereços internos da PPU
        uint8_t  nameTableIndex(uint16_t addr) const;
        uint16_t paletteIndex(uint16_t addr) const;

        // Depuração: desenha a nametable em "baseAddress" (sem scroll)
        void renderNameTableAt(uint16_t baseAddress, FrameBuffer& target) const;
        static uint8_t tilePixel(uint8_t low, uint8_t high, uint8_t column);

    private:
        // Bits dos registradores
        enum ControlBits : uint8_t
        {
            CTRL_NAMETABLE      = 0x03,  // Nametable base ($2000/$2400/$2800/$2C00)
            CTRL_INCREMENT_32   = 0x04,  // PPUDATA avança 32 (uma linha) em vez de 1
            CTRL_SPRITE_PATTERN = 0x08,  // Pattern table dos sprites 8x8 em $1000
            CTRL_BG_PATTERN     = 0x10,  // Pattern table do background em $1000
            CTRL_SPRITE_SIZE_16 = 0x20,  // Sprites 8x16
            CTRL_NMI_ENABLE     = 0x80,  // Gera NMI no início do vblank
        };
        enum MaskBits : uint8_t
        {
            MASK_GREYSCALE         = 0x01,  // Mantém só a coluna de cinzas da paleta
            MASK_SHOW_BG_LEFT      = 0x02,  // Background nos 8 pixels da esquerda
            MASK_SHOW_SPRITES_LEFT = 0x04,  // Sprites nos 8 pixels da esquerda
            MASK_SHOW_BG        = 0x08,
            MASK_SHOW_SPRITES   = 0x10,
            MASK_EMPHASIS       = 0xE0,  // Ênfase de vermelho, verde e azul
        };
        enum StatusBits : uint8_t
        {
            STATUS_SPRITE_OVERFLOW = 0x20,
            STATUS_SPRITE_ZERO_HIT = 0x40,
            STATUS_VBLANK          = 0x80,
        };

        std::shared_ptr<CartridgePort> cart;
        Bus* bus = nullptr;

        // Memória interna
        uint8_t tblName[2][1024]; // 2KB de memória de nome (Name Table)
        uint8_t tblPalette[32];   // 32 bytes de memória de paleta

        // Registradores visíveis pela CPU
        uint8_t  control = 0x00;     // $2000
        uint8_t  mask    = 0x00;     // $2001
        uint8_t  status  = 0x00;     // $2002
        uint8_t  data_buffer = 0x00;     // Leituras de $2007 chegam com um acesso de atraso

        // Registradores internos de scroll
        VramAddress vramAddress;         // v: endereço atual / posição sendo desenhada
        VramAddress tempAddress;         // t: valor montado por $2000/$2005/$2006
        uint8_t     fineX = 0x00;        // x: deslocamento horizontal dentro do tile
        bool        address_latch = false; // w: 1ª ou 2ª escrita em $2005/$2006

        BackgroundLayer background{*this};

        // Sprites
        ObjectAttributeMemory oam;
        uint8_t oam_addr = 0x00;         // $2003
        SpriteEvaluator evaluator;
        SpriteLayer sprites{*this};

        bool nmi = false;

        // Temporização
        int16_t  scanline = 0;      // -1 (pré-render) .. 260
        uint16_t cycle    = 0;      // 0 .. 340
        bool     frame_complete = false;
        bool     odd_frame = false;

        // Saída de vídeo
        FrameBuffer screen{256, 240};
};
