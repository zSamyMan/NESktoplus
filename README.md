# NESktop++
Experimental NES emulator written in C++ as the final project for the Object-Oriented Programming course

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
