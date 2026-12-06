#pragma once
#include <array>

#include "frontend-qt/SettingsPage.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QSlider;
class QTableWidget;
class EmuThread;
class GamepadBindButton;
class KeyBindButton;

class InterfaceSettingsPage : public SettingsPage
{
    public:
        explicit InterfaceSettingsPage(QWidget* parent = nullptr);
        QString title() const override { return "Interface"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        QComboBox* theme;
        QCheckBox* pauseOnFocusLoss;
        QCheckBox* startFullscreen;
        QCheckBox* hideCursor;
        QCheckBox* confirmClose;
};

class GameListSettingsPage : public SettingsPage
{
    public:
        explicit GameListSettingsPage(QWidget* parent = nullptr);
        QString title() const override { return "Lista de Jogos"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        void addDirectory(const QString& path, bool recursive);

        QTableWidget* directories;
        QLineEdit*    coversDirectory;
};

class EmulationSettingsPage : public SettingsPage
{
    public:
        explicit EmulationSettingsPage(QWidget* parent = nullptr);
        QString title() const override { return "Emulação"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        QCheckBox* limitSpeed;
        QComboBox* fastForward;
};

class GraphicsSettingsPage : public SettingsPage
{
    public:
        explicit GraphicsSettingsPage(QWidget* parent = nullptr);
        QString title() const override { return "Gráficos"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        QComboBox* aspect;
        QCheckBox* integerScaling;
        QCheckBox* smoothFiltering;
        QCheckBox* cropOverscan;
};

class OsdSettingsPage : public SettingsPage
{
    public:
        explicit OsdSettingsPage(QWidget* parent = nullptr);
        QString title() const override { return "Exibição na Tela"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        QCheckBox* showFps;
        QCheckBox* showSpeed;
        QCheckBox* showMessages;
};

class AudioSettingsPage : public SettingsPage
{
    public:
        explicit AudioSettingsPage(QWidget* parent = nullptr);
        QString title() const override { return "Áudio"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        QCheckBox* enabled;
        QSlider*   volume;
        QLabel*    volumeLabel;
        QCheckBox* muteOnFastForward;
};

// Teclado e gamepad lado a lado; "emu" fornece o estado dos gamepads para a captura
class ControllerSettingsPage : public SettingsPage
{
    public:
        explicit ControllerSettingsPage(const EmuThread* emu, QWidget* parent = nullptr);
        QString title() const override { return "Controles"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        void updateGamepadStatus();

        const EmuThread* emu;
        std::array<std::array<KeyBindButton*, AppSettings::BUTTON_COUNT>, AppSettings::PORT_COUNT>     keys{};
        std::array<std::array<GamepadBindButton*, AppSettings::BUTTON_COUNT>, AppSettings::PORT_COUNT> pads{};
        std::array<QCheckBox*, AppSettings::PORT_COUNT> stickAsDpad{};
        std::array<QLabel*, AppSettings::PORT_COUNT>    gamepadStatus{};
        QCheckBox* port2Enabled;
};

class HotkeySettingsPage : public SettingsPage
{
    public:
        explicit HotkeySettingsPage(const EmuThread* emu, QWidget* parent = nullptr);
        QString title() const override { return "Teclas de Atalho"; }
        QIcon   icon() const override;
        void load(const AppSettings::Values& values) override;
        void save(AppSettings::Values& values) const override;

    private:
        std::array<KeyBindButton*, int(AppSettings::Hotkey::Count)>     keys{};
        std::array<GamepadBindButton*, int(AppSettings::Hotkey::Count)> pads{};
};
