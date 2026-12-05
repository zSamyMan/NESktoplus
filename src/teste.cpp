/*
	R2A03 - An emulation of the 6502/2A03 processor
	"Thanks Dad for believing computers were gonna be a big deal..." - javidx9

	License (OLC-3)
	~~~~~~~~~~~~~~~

	Copyright 2018-2019 OneLoneCoder.com

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions
	are met:

	1. Redistributions or derivations of source code must retain the above
	copyright notice, this list of conditions and the following disclaimer.

	2. Redistributions or derivative works in binary form must reproduce
	the above copyright notice. This list of conditions and the following
	disclaimer must be reproduced in the documentation and/or other
	materials provided with the distribution.

	3. Neither the name of the copyright holder nor the names of its
	contributors may be used to endorse or promote products derived
	from this software without specific prior written permission.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
	"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
	LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
	A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
	HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
	SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
	LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
	DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
	THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
	(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
	OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

	Background
	~~~~~~~~~~
	I love this microprocessor. It was at the heart of two of my favourite
	machines, the BBC Micro, and the Nintendo Entertainment System, as well
	as countless others in that era. I learnt to program on the Model B, and
	I learnt to love games on the NES, so in many ways, this processor is
	why I am the way I am today.

	In February 2019, I decided to undertake a selfish personal project and
	build an NES emulator. Ive always wanted to, and as such I've avoided
	looking at source code for such things. This made making this a real
	personal challenge. I know its been done countless times, and very likely
	in far more clever and accurate ways than mine, but I'm proud of this.

	Datasheet: http://archive.6502.org/datasheets/rockwell_r650x_r651x.pdf

	Files: R2A03.h, R2A03.cpp

	Relevant Video: https://youtu.be/8XmxKPJDGU0

	Links
	~~~~~
	YouTube:	https://www.youtube.com/javidx9
				https://www.youtube.com/javidx9extra
	Discord:	https://discord.gg/WhwHUMV
	Twitter:	https://www.twitter.com/javidx9
	Twitch:		https://www.twitch.tv/javidx9
	GitHub:		https://www.github.com/onelonecoder
	Patreon:	https://www.patreon.com/javidx9
	Homepage:	https://www.onelonecoder.com

	Author
	~~~~~~
	David Barr, aka javidx9, �OneLoneCoder 2019
*/

#include <iostream>
#include <memory>
#include <string>

#include "bus.h"
#include "R2A03.h"
#include "CartridgePort.h"

#define OLC_PGE_APPLICATION
#include "olcPixelGameEngine.h"

// Janela de depuração: tela do NES à esquerda (2x), estado da CPU, código
// desmontado, paletas e pattern tables à direita.
class Demo_R2A03 : public olc::PixelGameEngine
{
public:
	explicit Demo_R2A03(std::shared_ptr<CartridgePort> cartridge)
		: cart(std::move(cartridge))
	{
		sAppName = "Nesktop Demo";
	}

private:
	Bus nes;
	std::shared_ptr<CartridgePort> cart;
	std::map<uint16_t, std::string> mapAsm;

	bool  bEmulationRun = false;
	bool  bShowOam = false;
	float fResidualTime = 0.0f;
	uint8_t nSelectedPalette = 0x00;

	std::string hex(uint32_t n, uint8_t d)
	{
		std::string s(d, '0');
		for (int i = d - 1; i >= 0; i--, n >>= 4)
			s[i] = "0123456789ABCDEF"[n & 0xF];
		return s;
	};

	void DrawCpu(int x, int y)
	{
		const R2A03& cpu = nes.getCpu();
		DrawString(x , y , "STATUS:", olc::WHITE);
		DrawString(x  + 64, y, "N", cpu.getFlag(R2A03::N) ? olc::GREEN : olc::RED);
		DrawString(x  + 80, y , "V", cpu.getFlag(R2A03::V) ? olc::GREEN : olc::RED);
		DrawString(x  + 96, y , "-", cpu.getFlag(R2A03::U) ? olc::GREEN : olc::RED);
		DrawString(x  + 112, y , "B", cpu.getFlag(R2A03::B) ? olc::GREEN : olc::RED);
		DrawString(x  + 128, y , "D", cpu.getFlag(R2A03::D) ? olc::GREEN : olc::RED);
		DrawString(x  + 144, y , "I", cpu.getFlag(R2A03::I) ? olc::GREEN : olc::RED);
		DrawString(x  + 160, y , "Z", cpu.getFlag(R2A03::Z) ? olc::GREEN : olc::RED);
		DrawString(x  + 178, y , "C", cpu.getFlag(R2A03::C) ? olc::GREEN : olc::RED);
		DrawString(x , y + 10, "PC: $" + hex(cpu.getPC(), 4));
		DrawString(x , y + 20, "A: $" +  hex(cpu.getA(), 2) + "  [" + std::to_string(cpu.getA()) + "]");
		DrawString(x , y + 30, "X: $" +  hex(cpu.getX(), 2) + "  [" + std::to_string(cpu.getX()) + "]");
		DrawString(x , y + 40, "Y: $" +  hex(cpu.getY(), 2) + "  [" + std::to_string(cpu.getY()) + "]");
		DrawString(x , y + 50, "Stack P: $" + hex(cpu.getSP(), 4));
	}

	void DrawPpu(int x, int y)
	{
		const R2C02& ppu = nes.getPpu();
		DrawString(x, y,      "PPU  scanline " + std::to_string(ppu.getScanline()) + "  ciclo " + std::to_string(ppu.getCycle()));
		DrawString(x, y + 10, "CTRL $" + hex(ppu.getControl(), 2) + "  MASK $" + hex(ppu.getMask(), 2) +
		                      "  STAT $" + hex(ppu.getStatus(), 2));
	}

	void DrawCode(int x, int y, int nLines)
	{
		auto it_a = mapAsm.find(nes.getCpu().getPC());
		int nLineY = (nLines >> 1) * 10 + y;
		if (it_a != mapAsm.end())
		{
			DrawString(x, nLineY, (*it_a).second, olc::CYAN);
			while (nLineY < (nLines * 10) + y)
			{
				nLineY += 10;
				if (++it_a != mapAsm.end())
				{
					DrawString(x, nLineY, (*it_a).second);
				}
			}
		}

		it_a = mapAsm.find(nes.getCpu().getPC());
		nLineY = (nLines >> 1) * 10 + y;
		if (it_a != mapAsm.end())
		{
			while (nLineY > y)
			{
				nLineY -= 10;
				if (--it_a != mapAsm.end())
				{
					DrawString(x, nLineY, (*it_a).second);
				}
			}
		}
	}

	// As 8 paletas (4 cores cada), com a selecionada destacada
	// Primeiros sprites da OAM: posição, tile e atributos
	void DrawOam(int x, int y, int nEntries)
	{
		const ObjectAttributeMemory& oam = nes.getPpu().getOam();
		DrawString(x, y, "OAMADDR $" + hex(nes.getPpu().getOamAddress(), 2));
		for (int i = 0; i < nEntries; i++)
		{
			SpriteEntry s = oam.sprite(i);
			DrawString(x, y + 10 + i * 10, hex(i, 2) + ": (" + std::to_string(s.x) + ", " + std::to_string(s.y) +
			           ") ID: " + hex(s.tileId, 2) + " AT: " + hex(s.attribute, 2));
		}
	}

	void DrawPalettes(int x, int y)
	{
		const int nSwatchSize = 6;
		for (int p = 0; p < 8; p++)
			for (int s = 0; s < 4; s++)
				FillRect(x + p * (nSwatchSize * 5) + s * nSwatchSize, y,
				         nSwatchSize, nSwatchSize, nes.getPpu().getColourFromPaletteRam(p, s));

		DrawRect(x + nSelectedPalette * (nSwatchSize * 5) - 1, y - 1, (nSwatchSize * 4), nSwatchSize, olc::WHITE);
	}

	// O PGE recebe Sprite* não-const, mas DrawSprite só lê o sprite:
	// o cast fica concentrado aqui para que a PPU possa expor referências const
	void DrawReadOnlySprite(int x, int y, const olc::Sprite& sprite, uint32_t scale = 1)
	{
		DrawSprite(x, y, const_cast<olc::Sprite*>(&sprite), scale);
	}

	// Executa até a PPU terminar um quadro
	void RunFrame()
	{
		do { nes.clock(); } while (!nes.getPpu().isFrameComplete());
		nes.getPpu().setFrameComplete(false);
	}

	// Executa até a CPU terminar a instrução atual e começar a próxima
	void StepInstruction()
	{
		do { nes.clock(); } while (!nes.getCpu().complete());
		do { nes.clock(); } while (nes.getCpu().complete());
	}

public:
	bool OnUserCreate() override
	{
		nes.insertCartridge(cart);
		mapAsm = nes.getCpu().disassemble(0x0000, 0xFFFF);
		nes.reset();
		return true;
	}

	bool OnUserUpdate(float fElapsedTime) override
	{
		Clear(olc::DARK_BLUE);

		if (GetKey(olc::Key::SPACE).bPressed) bEmulationRun = !bEmulationRun;
		if (GetKey(olc::Key::R).bPressed)     nes.reset();
		if (GetKey(olc::Key::P).bPressed)     nSelectedPalette = (nSelectedPalette + 1) & 0x07;
		if (GetKey(olc::Key::O).bPressed)     bShowOam = !bShowOam;

		if (bEmulationRun)
		{
			// Mantém ~60 quadros por segundo, independente da taxa da janela
			if (fResidualTime > 0.0f)
				fResidualTime -= fElapsedTime;
			else
			{
				fResidualTime += (1.0f / 60.0f) - fElapsedTime;
				RunFrame();
			}
		}
		else
		{
			if (GetKey(olc::Key::C).bPressed) StepInstruction();
			if (GetKey(olc::Key::F).bPressed) RunFrame();
		}

		DrawCpu(516, 2);
		DrawPpu(516, 62);
		if (bShowOam) DrawOam(516, 82, 23);
		else          DrawCode(516, 82, 24);

		DrawPalettes(516, 338);
		DrawReadOnlySprite(516, 348, nes.getPpu().getPatternTable(0, nSelectedPalette));
		DrawReadOnlySprite(648, 348, nes.getPpu().getPatternTable(1, nSelectedPalette));

		DrawReadOnlySprite(0, 0, nes.getPpu().getScreen(), 2);

		DrawString(516, 330 - 8, bEmulationRun ? "RODANDO" : "PAUSADO", bEmulationRun ? olc::GREEN : olc::YELLOW);
		return true;
	}
};

int main(int argc, char** argv)
{
	std::string sRomPath = (argc > 1) ? argv[1] : "roms/teste.nes";

	auto cart = std::make_shared<CartridgePort>(sRomPath);
	if (!cart->isValid())
	{
		std::cerr << "Nao foi possivel carregar '" << sRomPath << "'.\n"
		          << "Verifique se o arquivo existe, se e um .nes valido e se o mapper e suportado"
		          << " (mapper do arquivo: " << cart->mapperId() << ").\n";
		return 1;
	}

	std::cout << "Controles: ESPACO = rodar/pausar   C = passo (instrucao)   F = passo (quadro)"
	             "   R = reset   P = trocar paleta   O = OAM/codigo\n";

	Demo_R2A03 demo(cart);
	if (demo.Construct(780, 480, 2, 2))
		demo.Start();
	return 0;
}
