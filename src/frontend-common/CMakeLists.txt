# Código compartilhado pelos frontends: lista de jogos e saída de áudio
find_package(SDL2 REQUIRED CONFIG)

file(GLOB COMMON_SOURCES CONFIGURE_DEPENDS *.cpp *.h)

add_library(frontend-common STATIC ${COMMON_SOURCES})

# O SDL fica privado: nenhum header público depende dele. Sem SDL2main:
# SdlAudioOutput.cpp define SDL_MAIN_HANDLED
target_link_libraries(frontend-common PUBLIC nescore PRIVATE SDL2::SDL2)

# Os executáveis precisam da DLL do SDL ao lado deles no Windows
if(WIN32)
    install(IMPORTED_RUNTIME_ARTIFACTS SDL2::SDL2 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
