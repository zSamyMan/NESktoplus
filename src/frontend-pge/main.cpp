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
#include <vector>

#include "core/system/NesSystem.h"
#include "core/input/StandardController.h"
#include "frontend-common/GamepadBindings.h"
#include "frontend-common/SdlAudioOutput.h"
#include "frontend-common/SdlGamepadInput.h"

#define OLC_PGE_APPLICATION
#include "olc/olcPixelGameEngine.h"
#include "frontend-pge/FrameBufferSprite.h"

// Janela de depuração: tela do NES à esquerda (2x), estado da CPU, código
// desmontado, paletas e pattern tables à direita.
class Demo_R2A03 : public olc::PixelGameEngine
{
public:
	// "audioOutput" pode ser nullptr: a emulação usa o temporizador
	Demo_R2A03(NesSystem& system, AudioOutput* audioOutput)
		: nes(system), audio(audioOutput)
	{
		nes.connectInput(0, controller);
		sAppName = "Nesktop Demo";
	}

private:
	NesSystem& nes;
	AudioOutput* audio;
	std::vector<int16_t> audioSamples;
	std::shared_ptr<StandardController> controller = std::make_shared<StandardController>();
	SdlGamepadInput gamepads;                       // Aberto na thread do motor (OnUserCreate)
	GamepadBindings padBindings = GamepadBindings::defaults();
	bool    bGamepads = false;
	uint8_t nControllerState = 0x00;
	std::map<uint16_t, std::string> mapAsm;

	NesPalette        palette;
	FrameBuffer       patternBuffer{128, 128};
	FrameBufferSprite screenSprite{256, 240};
	FrameBufferSprite patternSprite[2] = { {128, 128}, {128, 128} };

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
		const R2A03& cpu = nes.cpu();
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
		const R2C02& ppu = nes.ppu();
		DrawString(x, y,      "PPU  scanline " + std::to_string(ppu.getScanline()) + "  ciclo " + std::to_string(ppu.getCycle()));
		DrawString(x, y + 10, "CTRL $" + hex(ppu.getControl(), 2) + "  MASK $" + hex(ppu.getMask(), 2) +
		                      "  STAT $" + hex(ppu.getStatus(), 2));
	}

	void DrawCode(int x, int y, int nLines)
	{
		auto it_a = mapAsm.find(nes.cpu().getPC());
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

		it_a = mapAsm.find(nes.cpu().getPC());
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
		const ObjectAttributeMemory& oam = nes.ppu().getOam();
		DrawString(x, y, "OAMADDR $" + hex(nes.ppu().getOamAddress(), 2));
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
				         nSwatchSize, nSwatchSize,
				         FrameBufferSprite::toPixel(palette, nes.ppu().getColourFromPaletteRam(p, s)));

		DrawRect(x + nSelectedPalette * (nSwatchSize * 5) - 1, y - 1, (nSwatchSize * 4), nSwatchSize, olc::WHITE);
	}

	// Converte uma imagem do núcleo e a desenha
	void DrawFrame(int x, int y, const FrameBuffer& frame, FrameBufferSprite& target, uint32_t scale = 1)
	{
		DrawSprite(x, y, target.update(frame, palette), scale);
	}

	void DrawPatternTable(int x, int y, uint8_t i)
	{
		nes.ppu().renderPatternTable(i, nSelectedPalette, patternBuffer);
		DrawFrame(x, y, patternBuffer, patternSprite[i]);
	}

public:
	// Teclado + primeiro gamepad -> controle 1
	void UpdateController()
	{
		using B = StandardController;
		const std::pair<olc::Key, B::Button> mapping[] =
		{
			{ olc::Key::X, B::A },         { olc::Key::Z, B::B },
			{ olc::Key::SHIFT, B::Select }, { olc::Key::ENTER, B::Start },
			{ olc::Key::UP, B::Up },       { olc::Key::DOWN, B::Down },
			{ olc::Key::LEFT, B::Left },   { olc::Key::RIGHT, B::Right },
		};

		uint8_t state = 0x00;
		for (const auto& [key, button] : mapping)
			if (GetKey(key).bHeld) state |= button;

		if (bGamepads)
		{
			for (const GamepadInput::Change& change : gamepads.poll())
				std::cout << "Gamepad " << (change.connected ? "conectado" : "desconectado")
				          << " (vaga " << change.slot + 1 << "): " << change.name << "\n";
			state |= padBindings.toNes(gamepads.state(0));
		}

		nControllerState = state;
		controller->setButtons(state);
	}

	// Barra sob a tela: botões do controle 1 (verdes quando pressionados) e o gamepad em uso
	void DrawInput(int x, int y)
	{
		static const char* names[8] = { "A", "B", "SELECT", "START", "CIMA", "BAIXO", "ESQ", "DIR" };
		DrawString(x, y, "CONTROLE 1:");
		int nx = x + 12 * 8;
		for (int b = 0; b < 8; b++)
		{
			DrawString(nx, y, names[b], (nControllerState & (1 << b)) ? olc::GREEN : olc::DARK_GREY);
			nx += (int(std::string(names[b]).size()) + 2) * 8;
		}

		std::string pad = bGamepads ? gamepads.name(0) : std::string("indisponivel");
		if (pad.empty()) pad = "nenhum";
		if (pad.size() > 26) pad = pad.substr(0, 26);
		DrawString(nx + 16, y, "GAMEPAD: " + pad, olc::WHITE);
	}

	// Envia o áudio gerado; com a emulação pausada (passo a passo) ele é descartado
	void FlushAudio(bool play)
	{
		audioSamples.clear();
		nes.drainAudio(audioSamples);
		if (play && audio)
			audio->queue(audioSamples.data(), audioSamples.size());
	}

	// Com áudio, a fila dita o ritmo: roda quadros enquanto houver menos de ~2 quadros de som
	void RunRealTime(float fElapsedTime)
	{
		if (audio)
		{
			const size_t target = 2 * 44100 / 60;
			for (int frames = 0; frames < 3 && audio->queuedSamples() < target; frames++)
			{
				nes.runFrame();
				FlushAudio(true);
			}
			return;
		}

		// Sem áudio: ~60 quadros por segundo, independente da taxa da janela
		if (fResidualTime > 0.0f)
			fResidualTime -= fElapsedTime;
		else
		{
			fResidualTime += (1.0f / 60.0f) - fElapsedTime;
			nes.runFrame();
			FlushAudio(false);
		}
	}

	bool OnUserCreate() override
	{
		mapAsm = nes.disassemble(0x0000, 0xFFFF);

		std::string error;
		bGamepads = gamepads.open(&error);
		if (!bGamepads)
			std::cerr << "Aviso: sem gamepads (" << error << ")\n";
		return true;
	}

	bool OnUserDestroy() override
	{
		gamepads.close();       // Na mesma thread em que foi aberto
		return true;
	}

	bool OnUserUpdate(float fElapsedTime) override
	{
		Clear(olc::DARK_BLUE);

		if (GetKey(olc::Key::SPACE).bPressed) bEmulationRun = !bEmulationRun;
		if (GetKey(olc::Key::R).bPressed)     nes.reset();
		if (GetKey(olc::Key::P).bPressed)     nSelectedPalette = (nSelectedPalette + 1) & 0x07;
		if (GetKey(olc::Key::O).bPressed)     bShowOam = !bShowOam;
		UpdateController();

		if (bEmulationRun)
			RunRealTime(fElapsedTime);
		else
		{
			if (GetKey(olc::Key::C).bPressed) nes.stepInstruction();
			if (GetKey(olc::Key::F).bPressed) nes.runFrame();
			FlushAudio(false);
		}

		DrawCpu(516, 2);
		DrawPpu(516, 62);
		if (bShowOam) DrawOam(516, 82, 23);
		else          DrawCode(516, 82, 24);

		DrawPalettes(516, 338);
		DrawPatternTable(516, 348, 0);
		DrawPatternTable(648, 348, 1);

		DrawFrame(0, 0, nes.frame(), screenSprite, 2);

		DrawString(516, 330 - 8, bEmulationRun ? "RODANDO" : "PAUSADO", bEmulationRun ? olc::GREEN : olc::YELLOW);
		DrawInput(4, 486);
		return true;
	}
};

int main(int argc, char** argv)
{
	std::string sRomPath = (argc > 1) ? argv[1] : "roms/teste.nes";

	NesSystem nes;
	std::string error;
	if (!nes.loadCartridge(sRomPath, &error))
	{
		std::cerr << "Erro: " << error << "\n";
		return 1;
	}

	std::cout << "Depuracao: ESPACO = rodar/pausar   C = passo (instrucao)   F = passo (quadro)"
	             "   R = reset   P = trocar paleta   O = OAM/codigo\n"
	             "Controle 1: setas = direcional   X = A   Z = B   SHIFT = Select   ENTER = Start\n"
	             "Gamepad: o primeiro conectado tambem controla o controle 1 (botao da direita = A, de baixo = B)\n";

	SdlAudioOutput audio;
	std::string audioError;
	bool hasAudio = audio.open(44100, &audioError);
	if (hasAudio)
		nes.setAudioSampleRate(44100);
	else
		std::cerr << "Aviso: sem audio (" << audioError << ")\n";

	Demo_R2A03 demo(nes, hasAudio ? &audio : nullptr);
	if (demo.Construct(780, 498, 2, 2))   // 480 da tela do NES (2x) + barra do controle
		demo.Start();
	return 0;
}
