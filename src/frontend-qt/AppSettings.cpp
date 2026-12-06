#include "frontend-qt/AppSettings.h"

#include <QDir>
#include <QKeySequence>
#include <QSettings>
#include <QStandardPaths>

namespace
{
    QSettings& store()
    {
        static QSettings settings(QSettings::IniFormat, QSettings::UserScope, "Nesktop", "nesktop");
        return settings;
    }

    // Tecla removida é gravada como "None"; chave ausente usa o padrão
    QString keyToText(int key)
    {
        return key == 0 ? QString("None") : QKeySequence(key).toString(QKeySequence::PortableText);
    }

    int textToKey(const QString& text, int fallback)
    {
        if (text == "None") return 0;
        QKeySequence sequence(text, QKeySequence::PortableText);
        return sequence.isEmpty() ? fallback : sequence[0].toCombined();
    }

    // Controle do gamepad pelo nome estável ("East", "RightTrigger"...); chave ausente usa o padrão
    GamepadControl readControl(const QSettings& s, const QString& key, GamepadControl fallback)
    {
        return s.contains(key) ? GamepadControls::fromId(s.value(key).toString().toStdString()) : fallback;
    }
}

AppSettings::AppSettings(QObject* parent)
    : QObject(parent)
{
    load();
}

void AppSettings::setValues(const Values& values)
{
    current = values;
    save();
    emit changed();
}

QByteArray AppSettings::windowGeometry() const
{
    return store().value("UI/Geometry").toByteArray();
}

void AppSettings::setWindowGeometry(const QByteArray& geometry)
{
    store().setValue("UI/Geometry", geometry);
}

AppSettings::Values AppSettings::defaults()
{
    Values v;
    v.gameList.coversDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/covers";

    v.controllers.keys[0] = { Qt::Key_X, Qt::Key_Z, Qt::Key_Shift, Qt::Key_Return,
                              Qt::Key_Up, Qt::Key_Down, Qt::Key_Left, Qt::Key_Right };
    v.controllers.keys[1] = { Qt::Key_K, Qt::Key_J, Qt::Key_U, Qt::Key_I,
                              Qt::Key_W, Qt::Key_S, Qt::Key_A, Qt::Key_D };

    v.controllers.gamepads = { GamepadBindings::defaults(), GamepadBindings::defaults() };

    v.hotkeys = { Qt::Key_Space, Qt::Key_F2, Qt::Key_F11, Qt::Key_Tab, Qt::Key_F4, Qt::Key_F12 };
    v.gamepadHotkeys.fill(GamepadControl::None);
    v.gamepadHotkeys[int(Hotkey::FastForward)] = GamepadControl::RightTrigger;
    return v;
}

QString AppSettings::buttonName(int button)
{
    static const char* names[BUTTON_COUNT] = { "A", "B", "Select", "Start", "Cima", "Baixo", "Esquerda", "Direita" };
    return names[button];
}

QString AppSettings::hotkeyName(Hotkey hotkey)
{
    switch (hotkey)
    {
        case Hotkey::Pause:       return "Pausar / Continuar";
        case Hotkey::Reset:       return "Reiniciar";
        case Hotkey::Fullscreen:  return "Tela Cheia";
        case Hotkey::FastForward: return "Avanço Rápido (segurar)";
        case Hotkey::CloseGame:   return "Fechar Jogo";
        case Hotkey::Screenshot:  return "Captura de Tela";
        default:                  return {};
    }
}

QString AppSettings::keyName(int key)
{
    return key == 0 ? "Nenhuma" : QKeySequence(key).toString(QKeySequence::NativeText);
}

QString AppSettings::gamepadControlName(GamepadControl control)
{
    return QString::fromUtf8(GamepadControls::label(control));
}

void AppSettings::load()
{
    QSettings& s = store();
    Values d = defaults();
    Values& v = current;

    v.ui.theme                  = Theme(s.value("UI/Theme", int(d.ui.theme)).toInt());
    v.ui.pauseOnFocusLoss       = s.value("UI/PauseOnFocusLoss", d.ui.pauseOnFocusLoss).toBool();
    v.ui.startFullscreen        = s.value("UI/StartFullscreen", d.ui.startFullscreen).toBool();
    v.ui.hideCursorInFullscreen = s.value("UI/HideCursorInFullscreen", d.ui.hideCursorInFullscreen).toBool();
    v.ui.confirmCloseGame       = s.value("UI/ConfirmCloseGame", d.ui.confirmCloseGame).toBool();

    int count = s.beginReadArray("GameList/Directories");
    for (int i = 0; i < count; i++)
    {
        s.setArrayIndex(i);
        v.gameList.directories.append({ s.value("Path").toString(), s.value("Recursive", true).toBool() });
    }
    s.endArray();
    v.gameList.coversDirectory = s.value("GameList/CoversDirectory", d.gameList.coversDirectory).toString();
    v.gameList.view            = GameListView(s.value("GameList/View", int(d.gameList.view)).toInt());
    v.gameList.showTitles      = s.value("GameList/ShowTitles", d.gameList.showTitles).toBool();
    v.gameList.showListCovers  = s.value("GameList/ShowListCovers", d.gameList.showListCovers).toBool();

    v.emulation.limitSpeed       = s.value("Emulation/LimitSpeed", d.emulation.limitSpeed).toBool();
    v.emulation.fastForwardSpeed = s.value("Emulation/FastForwardSpeed", d.emulation.fastForwardSpeed).toInt();

    v.graphics.aspect          = AspectRatio(s.value("Graphics/Aspect", int(d.graphics.aspect)).toInt());
    v.graphics.integerScaling  = s.value("Graphics/IntegerScaling", d.graphics.integerScaling).toBool();
    v.graphics.smoothFiltering = s.value("Graphics/SmoothFiltering", d.graphics.smoothFiltering).toBool();
    v.graphics.cropOverscan    = s.value("Graphics/CropOverscan", d.graphics.cropOverscan).toBool();

    v.osd.showFps      = s.value("OSD/ShowFps", d.osd.showFps).toBool();
    v.osd.showSpeed    = s.value("OSD/ShowSpeed", d.osd.showSpeed).toBool();
    v.osd.showMessages = s.value("OSD/ShowMessages", d.osd.showMessages).toBool();

    v.audio.enabled           = s.value("Audio/Enabled", d.audio.enabled).toBool();
    v.audio.volume            = s.value("Audio/Volume", d.audio.volume).toInt();
    v.audio.muteOnFastForward = s.value("Audio/MuteOnFastForward", d.audio.muteOnFastForward).toBool();

    for (int port = 0; port < PORT_COUNT; port++)
        for (int b = 0; b < BUTTON_COUNT; b++)
            v.controllers.keys[port][b] = textToKey(
                s.value(QString("Controller%1/%2").arg(port + 1).arg(buttonName(b))).toString(),
                d.controllers.keys[port][b]);
    v.controllers.port2Enabled = s.value("Controller2/Enabled", d.controllers.port2Enabled).toBool();

    for (int port = 0; port < PORT_COUNT; port++)
    {
        const QString group = QString("Controller%1/").arg(port + 1);
        GamepadBindings& pad = v.controllers.gamepads[port];
        for (int b = 0; b < BUTTON_COUNT; b++)
            pad.buttons[b] = readControl(s, group + "Pad" + buttonName(b), d.controllers.gamepads[port].buttons[b]);
        pad.stickAsDpad = s.value(group + "PadStickAsDpad", d.controllers.gamepads[port].stickAsDpad).toBool();
    }

    for (int h = 0; h < int(Hotkey::Count); h++)
    {
        v.hotkeys[h]        = textToKey(s.value(QString("Hotkeys/%1").arg(h)).toString(), d.hotkeys[h]);
        v.gamepadHotkeys[h] = readControl(s, QString("GamepadHotkeys/%1").arg(h), d.gamepadHotkeys[h]);
    }
}

void AppSettings::save() const
{
    QSettings& s = store();
    const Values& v = current;

    s.setValue("UI/Theme", int(v.ui.theme));
    s.setValue("UI/PauseOnFocusLoss", v.ui.pauseOnFocusLoss);
    s.setValue("UI/StartFullscreen", v.ui.startFullscreen);
    s.setValue("UI/HideCursorInFullscreen", v.ui.hideCursorInFullscreen);
    s.setValue("UI/ConfirmCloseGame", v.ui.confirmCloseGame);

    s.beginWriteArray("GameList/Directories", v.gameList.directories.size());
    for (int i = 0; i < v.gameList.directories.size(); i++)
    {
        s.setArrayIndex(i);
        s.setValue("Path", v.gameList.directories[i].path);
        s.setValue("Recursive", v.gameList.directories[i].recursive);
    }
    s.endArray();
    s.setValue("GameList/CoversDirectory", v.gameList.coversDirectory);
    s.setValue("GameList/View", int(v.gameList.view));
    s.setValue("GameList/ShowTitles", v.gameList.showTitles);
    s.setValue("GameList/ShowListCovers", v.gameList.showListCovers);

    s.setValue("Emulation/LimitSpeed", v.emulation.limitSpeed);
    s.setValue("Emulation/FastForwardSpeed", v.emulation.fastForwardSpeed);

    s.setValue("Graphics/Aspect", int(v.graphics.aspect));
    s.setValue("Graphics/IntegerScaling", v.graphics.integerScaling);
    s.setValue("Graphics/SmoothFiltering", v.graphics.smoothFiltering);
    s.setValue("Graphics/CropOverscan", v.graphics.cropOverscan);

    s.setValue("OSD/ShowFps", v.osd.showFps);
    s.setValue("OSD/ShowSpeed", v.osd.showSpeed);
    s.setValue("OSD/ShowMessages", v.osd.showMessages);

    s.setValue("Audio/Enabled", v.audio.enabled);
    s.setValue("Audio/Volume", v.audio.volume);
    s.setValue("Audio/MuteOnFastForward", v.audio.muteOnFastForward);

    for (int port = 0; port < PORT_COUNT; port++)
        for (int b = 0; b < BUTTON_COUNT; b++)
            s.setValue(QString("Controller%1/%2").arg(port + 1).arg(buttonName(b)), keyToText(v.controllers.keys[port][b]));
    s.setValue("Controller2/Enabled", v.controllers.port2Enabled);

    for (int port = 0; port < PORT_COUNT; port++)
    {
        const QString group = QString("Controller%1/").arg(port + 1);
        const GamepadBindings& pad = v.controllers.gamepads[port];
        for (int b = 0; b < BUTTON_COUNT; b++)
            s.setValue(group + "Pad" + buttonName(b), GamepadControls::id(pad.buttons[b]));
        s.setValue(group + "PadStickAsDpad", pad.stickAsDpad);
    }

    for (int h = 0; h < int(Hotkey::Count); h++)
    {
        s.setValue(QString("Hotkeys/%1").arg(h), keyToText(v.hotkeys[h]));
        s.setValue(QString("GamepadHotkeys/%1").arg(h), GamepadControls::id(v.gamepadHotkeys[h]));
    }

    s.sync();
}
