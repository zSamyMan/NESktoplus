# Nesktop: build multiplataforma (Linux e Windows). Cada componente tem o seu
# CMakeLists.txt, espelhando a arquitetura:
#
#   src/core/             núcleo de emulação, sem dependências  -> nescore (lib)
#   src/frontend-common/  código comum dos frontends (SDL2)     -> frontend-common (lib)
#   src/frontend-qt/      frontend principal (Qt 6)             -> nesktop-qt
#   src/frontend-pge/     frontend de depuração (olcPGE)        -> nesktop
#
# No Linux, o Makefile da raiz continua disponível para o fluxo de sempre.

cmake_minimum_required(VERSION 3.21)
project(Nesktop VERSION 0.0.1 LANGUAGES CXX)

option(NESKTOP_BUILD_QT  "Compila o frontend Qt (nesktop-qt)"       ON)
option(NESKTOP_BUILD_PGE "Compila o frontend de depuração (nesktop)" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

if(MSVC)
    # /utf-8: os fontes (textos da interface) estão em UTF-8; sem isto o MSVC
    # os leria na página de código local e os acentos sairiam corrompidos
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra)
endif()

include(GNUInstallDirs)

add_subdirectory(src/core)

if(NESKTOP_BUILD_QT OR NESKTOP_BUILD_PGE)
    add_subdirectory(src/frontend-common)
endif()

if(NESKTOP_BUILD_QT)
    add_subdirectory(src/frontend-qt)
endif()

if(NESKTOP_BUILD_PGE)
    add_subdirectory(src/frontend-pge)
endif()
