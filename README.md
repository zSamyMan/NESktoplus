# NESktop++

Experimental Nintendo Entertainment System (NES) emulator written in C++ as the
final project for the Object-Oriented Programming course.

This project is a proof of concept: its main goal is to apply object-oriented design
(encapsulation, polymorphism, reuse and design patterns) to a real system, not to
reach broad game compatibility or accuracy. For now, only games that use **Mapper 0 (NROM)** are supported and validated.

## Features

- Cycle-based emulation of the three main chips: the **2A03 CPU** (official 6502
  instruction set), the **2C02 PPU** (background, sprites, scrolling, colour emphasis)
  and the **APU** (two pulse channels, triangle, noise and DMC).
- iNES and NES 2.0 ROM loading, with validation of the file header.
- Standard controller input from the keyboard and from gamepads (SDL2, hot-plug supported).
- **Qt 6 desktop frontend**: game list and grid with covers, search, per-game
  properties, fast-forward, screenshots and settings for interface, graphics,
  audio, controls and hotkeys. Light and dark themes.
- **Debug frontend**: shows CPU registers, disassembly, PPU state, OAM, palettes and
  pattern tables, with step-by-instruction and step-by-frame execution.
- Builds on Linux and Windows.

### Default controls

| NES button | Key | | Action | Key |
| --- | --- | --- | --- | --- |
| A | X | | Pause | Space |
| B | Z | | Reset | F2 |
| Select | Shift | | Fullscreen | F11 |
| Start | Enter | | Fast-forward | Tab |
| D-pad | Arrow keys | | Close game | F4 |
| | | | Screenshot | F12 |

All keyboard bindings can be changed under *Configurações → Controles / Teclas de Atalho*.

**Gamepads** work alongside the keyboard: the first one connected drives port 1 and the
second, port 2. By default, buttons follow their position on the pad (right face button =
NES A, bottom = NES B, Back = Select, Start = Start, D-pad and left stick move) and holding
the right trigger fast-forwards. Gamepad buttons and hotkeys can be remapped in the same
settings pages, in the *Gamepad* column. The debug frontend also reads the first gamepad
and shows the controller state below the game screen.

## Repository layout

```
src/
├── core/                 Emulation core (static library "nescore", standard C++ only)
│   ├── system/           NesSystem: the facade used by every frontend
│   ├── bus/              Bus (memory map, clock, DMA) and OamDma
│   ├── cpu/              R2A03, instructions, operations and addressing modes
│   ├── ppu/              R2C02, background/sprite layers, OAM, FrameBuffer, palette
│   ├── apu/              Apu, the five sound channels, frame counter, audio buffer
│   ├── cartridge/        CartridgePort (iNES loader) and mappers
│   └── input/            InputDevice interface and StandardController
├── frontend-common/      Code shared by the frontends: game list, SDL2 audio and gamepads
├── frontend-qt/          Main Qt 6 frontend (nesktop-qt) and its resources (icons)
└── frontend-pge/         Debug frontend built on olcPixelGameEngine (nesktop)
third_party/olc/          olcPixelGameEngine (single header, used only by the debug frontend)
docs/diagramas/           UML class diagram (PlantUML source, PNG and SVG)
CMakeLists.txt, Makefile  Build files (one CMakeLists.txt per component)
```

## Architecture

The emulator follows a **component architecture**, inspired by
[DuckStation](https://github.com/stenzek/duckstation):

```
  nesktop-qt (Qt 6)     nesktop (olcPGE)
        │      \          /      │
        │    frontend-common (SDL2)
        │           │            │
        └───────► nescore ◄──────┘
```

- The **core** (`nescore`) is a static library that depends on nothing but the C++
  standard library. It knows nothing about windows, audio devices or keyboards.
- The **frontends** are separate executables that use the core only through the
  `NesSystem` facade. They send commands (load a game, run a frame, button state) and
  receive back a `FrameBuffer` with NES colours and 16-bit PCM audio samples.
- External libraries (Qt, SDL2, olcPixelGameEngine) live only at the edges, in the
  frontends, as adapters to those neutral formats.

This keeps dependencies pointing in one direction, which brings three practical
benefits: the core can be unit-tested in isolation, new frontends reuse it without
touching emulation code, and porting to another platform only affects the frontends.
In the Qt frontend, emulation runs on its own thread and talks to the interface
through a command queue and Qt signals, so the window stays responsive.

## Class structure

Inside the core, each package mirrors a chip or part of the real console:

- **`NesSystem` (Facade)** owns the `Bus` and the loaded cartridge, and is the single
  entry point for frontends.
- **`Bus` (Mediator)** owns the CPU, PPU, APU and DMA unit, and holds the cartridge
  and up to two input devices. Components never reference each other directly:
  every read and write goes through the bus, which implements the memory map.
- **CPU.** `R2A03` implements the `CpuContext` interface and holds a table of 256
  `Instruction` objects (Command). Each instruction combines an `Operation` (32
  classes such as `AddWithCarry`, `Load`, `Branch`) with an `AddressingMode`
  (13 modes). Both are Strategy hierarchies, and `ZeroPageBase` / `AbsoluteBase` use
  Template Method so that indexed variants share one implementation.
- **PPU.** `R2C02` implements the `PpuMemory` interface and is composed of
  `BackgroundLayer`, `SpriteEvaluator`, `SpriteLayer`, `ObjectAttributeMemory` and a
  `FrameBuffer`. `NesPalette` converts NES colours to RGB for the frontends.
- **APU.** `Apu` drives `PulseChannel` (×2), `TriangleChannel`, `NoiseChannel` and
  `DmcChannel` polymorphically through the `Channel` interface, then mixes and
  resamples their output in an `AudioBuffer`.
- **Cartridge.** `CartridgePort` parses the ROM header and creates the matching
  `Mapper` (Strategy); `Mapper000` is the implemented one.
- **Input.** `StandardController` implements the `InputDevice` interface.

Two conventions run through the code:

- **Composition for parts of the console, aggregation for what is plugged in.**
  CPU, PPU and APU are members of the `Bus`; cartridges and controllers are shared
  pointers that can be connected and removed at run time.
- **Private overrides.** Concrete classes declare the interface methods they
  implement as `private`, so they can only be called through the interface. For
  example, only an `Operation` holding a `CpuContext&` can write CPU registers.

The full class diagram is in [`docs/diagramas/classes.svg`](docs/diagramas/classes.svg)
(source: [`classes.puml`](docs/diagramas/classes.puml); regenerate with
`plantuml -tsvg classes.puml`).

## Building

Requirements: a C++17 compiler, CMake 3.21+, Qt 6.3+ (Widgets) and SDL2.

### Linux

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build build -j
cmake --install build      # optional: binary, .desktop file and icons
```

The root `Makefile` (`make`, `make install`) remains available as an alternative.

### Windows (MSYS2 UCRT64)

```sh
pacman -S mingw-w64-ucrt-x86_64-{toolchain,cmake,ninja,qt6-base,qt6-tools,SDL2}
cmake -S . -B build -G Ninja
cmake --build build
cmake --install build --prefix dist   # runs windeployqt and copies SDL2.dll
```

`dist/bin` then contains a self-contained `nesktop-qt.exe` ready to distribute.
With MSVC, use Qt from the official installer and SDL2 from vcpkg
(`-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`).

Options: `-DNESKTOP_BUILD_QT=OFF` / `-DNESKTOP_BUILD_PGE=OFF` skip either frontend.

## License

Released under the GNU General Public License v3.0 (see [`LICENSE`](LICENSE)).
Bundled Breeze icons are LGPL-3.0-or-later; see
`src/frontend-qt/resources/icons/licenses/`.
