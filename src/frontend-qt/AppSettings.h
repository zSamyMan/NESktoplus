#pragma once
#include <QList>
#include <QObject>
#include <QString>
#include <array>

#include "frontend-common/GamepadBindings.h"

// Configurações do frontend Qt, gravadas em INI (~/.config/Nesktop/nesktop.ini).
class AppSettings : public QObject
{
    Q_OBJECT

    public:
        enum class Theme        { System, FusionDark, FusionLight };
        enum class AspectRatio  { Ratio4x3, PixelAspect8x7, Square, Stretch };
        enum class GameListView { List, Grid };
        enum class Hotkey       { Pause, Reset, Fullscreen, FastForward, CloseGame, Screenshot, Count };

        static constexpr int BUTTON_COUNT = 8;      // Ordem do StandardController: A, B, Select, Start, ↑, ↓, ←, →
        static constexpr int PORT_COUNT   = 2;

        struct GameDirectory
        {
            QString path;
            bool    recursive = true;

            bool operator==(const GameDirectory& other) const { return path == other.path && recursive == other.recursive; }
        };

        struct Values
        {
            struct
            {
                Theme theme = Theme::System;
                bool  pauseOnFocusLoss = false;
                bool  startFullscreen = false;
                bool  hideCursorInFullscreen = true;
                bool  confirmCloseGame = false;
            } ui;

            struct
            {
                QList<GameDirectory> directories;
                QString      coversDirectory;
                GameListView view = GameListView::Grid;
                bool         showTitles = true;
                bool         showListCovers = false;
            } gameList;

            struct
            {
                bool limitSpeed = true;
                int  fastForwardSpeed = 3;          // 0 = sem limite
            } emulation;

            struct
            {
                AspectRatio aspect = AspectRatio::Ratio4x3;
                bool integerScaling = false;
                bool smoothFiltering = false;
                bool cropOverscan = false;
            } graphics;

            struct
            {
                bool showFps = false;
                bool showSpeed = false;
                bool showMessages = true;
            } osd;

            struct
            {
                bool enabled = true;
                int  volume = 100;                  // 0..100
                bool muteOnFastForward = true;
            } audio;

            struct
            {
                std::array<std::array<int, BUTTON_COUNT>, PORT_COUNT> keys{};
                std::array<GamepadBindings, PORT_COUNT>               gamepads{};
                bool port2Enabled = false;
            } controllers;

            std::array<int, int(Hotkey::Count)>            hotkeys{};
            std::array<GamepadControl, int(Hotkey::Count)> gamepadHotkeys{};
        };

        explicit AppSettings(QObject* parent = nullptr);

        const Values& values() const { return current; }
        void setValues(const Values& values);

        QByteArray windowGeometry() const;
        void       setWindowGeometry(const QByteArray& geometry);

        static Values  defaults();
        static QString buttonName(int button);
        static QString hotkeyName(Hotkey hotkey);
        static QString keyName(int key);
        static QString gamepadControlName(GamepadControl control);

    signals:
        void changed();

    private:
        void load();
        void save() const;

        Values current;
};
