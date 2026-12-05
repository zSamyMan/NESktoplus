# Núcleo: só a biblioteca padrão do C++, nenhuma dependência externa
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS *.cpp *.h)

add_library(nescore STATIC ${CORE_SOURCES})

# Os includes do projeto partem de src/ (ex.: "core/ppu/R2C02.h")
target_include_directories(nescore PUBLIC ${PROJECT_SOURCE_DIR}/src)
