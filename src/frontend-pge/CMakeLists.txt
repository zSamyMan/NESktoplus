# Frontend de depuração com olcPixelGameEngine (aplicação de console)
add_executable(nesktop main.cpp FrameBufferSprite.h)

# SYSTEM: os avisos do header do PGE não poluem o build
target_include_directories(nesktop SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/third_party)
target_link_libraries(nesktop PRIVATE frontend-common)

# Bibliotecas de janela/OpenGL que o PGE usa em cada plataforma
if(WIN32)
    target_link_libraries(nesktop PRIVATE user32 gdi32 opengl32 gdiplus shlwapi dwmapi)
else()
    find_package(X11 REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(PNG REQUIRED)
    find_package(Threads REQUIRED)
    target_link_libraries(nesktop PRIVATE X11::X11 OpenGL::GL PNG::PNG Threads::Threads)
endif()

install(TARGETS nesktop RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
