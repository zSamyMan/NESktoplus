# Frontend principal em Qt 6
find_package(Qt6 6.3 REQUIRED COMPONENTS Widgets)

# moc para as classes com Q_OBJECT e rcc para os recursos embutidos (ícones)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

file(GLOB QT_SOURCES CONFIGURE_DEPENDS *.cpp *.h)

# WIN32: aplicação gráfica no Windows, sem janela de console
qt_add_executable(nesktop-qt WIN32 ${QT_SOURCES} resources/resources.qrc)

if(WIN32)
    target_sources(nesktop-qt PRIVATE resources/windows/nesktop.rc)
endif()

target_link_libraries(nesktop-qt PRIVATE frontend-common Qt6::Widgets)

install(TARGETS nesktop-qt RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(WIN32)
    # windeployqt: copia as DLLs, plugins e traduções do Qt (e o runtime do
    # compilador) para a pasta de instalação, deixando-a pronta para distribuir
    qt_generate_deploy_app_script(TARGET nesktop-qt
                                  OUTPUT_SCRIPT deploy_script
                                  NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${deploy_script})
elseif(UNIX AND NOT APPLE)
    # Integração com o desktop, igual ao "make install"
    set(QT_RES ${CMAKE_CURRENT_SOURCE_DIR}/resources)
    set(BINDIR ${CMAKE_INSTALL_FULL_BINDIR})
    configure_file(${QT_RES}/nesktop.desktop.in nesktop.desktop @ONLY)

    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/nesktop.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${QT_RES}/icons/nesktop-black.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/48x48/apps RENAME nesktop.png)
    install(FILES ${QT_RES}/icons/nesktop-white.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/breeze-dark/apps/48 RENAME nesktop.png)
endif()
