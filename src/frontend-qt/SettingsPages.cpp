#include "frontend-qt/SettingsPages.h"
#include "frontend-qt/EmuThread.h"
#include "frontend-qt/GamepadBindButton.h"
#include "frontend-qt/Icons.h"
#include "frontend-qt/KeyBindButton.h"
#include "frontend-qt/SettingsWindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSlider>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
    // Grupo com título e layout de formulário
    QFormLayout* addGroup(QVBoxLayout* page, const QString& title)
    {
        auto* group = new QGroupBox(title);
        auto* form = new QFormLayout(group);
        page->addWidget(group);
        return form;
    }

    QVBoxLayout* pageLayout(QWidget* page)
    {
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);
        return layout;
    }

    QLabel* hint(const QString& text)
    {
        auto* label = new QLabel(text);
        label->setWordWrap(true);
        label->setEnabled(false);
        return label;
    }

    // Grade "nome | teclado | gamepad", com cabeçalho
    QGridLayout* bindingGrid()
    {
        auto* grid = new QGridLayout;
        grid->setColumnStretch(1, 1);
        grid->setColumnStretch(2, 1);
        auto* keyboard = new QLabel("<b>Teclado</b>");
        auto* gamepad  = new QLabel("<b>Gamepad</b>");
        grid->addWidget(keyboard, 0, 1);
        grid->addWidget(gamepad, 0, 2);
        return grid;
    }

    // Controles pressionados em qualquer gamepad: a captura não depende da porta
    GamepadBindButton::StateSource anyGamepad(const EmuThread* emu)
    {
        if (!emu) return {};
        return [emu] { return emu->gamepadState(0) | emu->gamepadState(1); };
    }
}

// Interface

InterfaceSettingsPage::InterfaceSettingsPage(QWidget* parent)
    : SettingsPage(parent)
    , theme(new QComboBox)
    , pauseOnFocusLoss(new QCheckBox("Pausar quando a janela perder o foco"))
    , startFullscreen(new QCheckBox("Iniciar jogos em tela cheia"))
    , hideCursor(new QCheckBox("Ocultar o cursor em tela cheia"))
    , confirmClose(new QCheckBox("Confirmar antes de fechar o jogo"))
{
    theme->addItems({ "Padrão do Sistema", "Fusion Escuro", "Fusion Claro" });

    auto* layout = pageLayout(this);
    QFormLayout* appearance = addGroup(layout, "Aparência");
    appearance->addRow("Tema:", theme);

    QFormLayout* behaviour = addGroup(layout, "Comportamento");
    behaviour->addRow(pauseOnFocusLoss);
    behaviour->addRow(startFullscreen);
    behaviour->addRow(hideCursor);
    behaviour->addRow(confirmClose);
    layout->addStretch();
}

QIcon InterfaceSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Interface); }

void InterfaceSettingsPage::load(const AppSettings::Values& v)
{
    theme->setCurrentIndex(int(v.ui.theme));
    pauseOnFocusLoss->setChecked(v.ui.pauseOnFocusLoss);
    startFullscreen->setChecked(v.ui.startFullscreen);
    hideCursor->setChecked(v.ui.hideCursorInFullscreen);
    confirmClose->setChecked(v.ui.confirmCloseGame);
}

void InterfaceSettingsPage::save(AppSettings::Values& v) const
{
    v.ui.theme                  = AppSettings::Theme(theme->currentIndex());
    v.ui.pauseOnFocusLoss       = pauseOnFocusLoss->isChecked();
    v.ui.startFullscreen        = startFullscreen->isChecked();
    v.ui.hideCursorInFullscreen = hideCursor->isChecked();
    v.ui.confirmCloseGame       = confirmClose->isChecked();
}

// Lista de jogos

GameListSettingsPage::GameListSettingsPage(QWidget* parent)
    : SettingsPage(parent)
    , directories(new QTableWidget(0, 2))
    , coversDirectory(new QLineEdit)
{
    directories->setHorizontalHeaderLabels({ "Diretório", "Recursivo" });
    directories->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    directories->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    directories->verticalHeader()->hide();
    directories->setSelectionBehavior(QAbstractItemView::SelectRows);
    directories->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* add    = new QPushButton(themedIcon({ "list-add" }), "Adicionar...");
    auto* remove = new QPushButton(themedIcon({ "list-remove" }), "Remover");
    connect(add, &QPushButton::clicked, this, [this]
    {
        const QString dir = QFileDialog::getExistingDirectory(this, "Selecionar Diretório dos Jogos");
        if (!dir.isEmpty()) addDirectory(dir, true);
    });
    connect(remove, &QPushButton::clicked, this, [this]
    {
        const int row = directories->currentRow();
        if (row >= 0) directories->removeRow(row);
    });

    auto* layout = pageLayout(this);
    auto* dirGroup = new QGroupBox("Diretórios dos Jogos");
    auto* dirLayout = new QVBoxLayout(dirGroup);
    dirLayout->addWidget(hint("Os arquivos .nes destes diretórios aparecem na lista de jogos. "
                              "Diretórios recursivos incluem as subpastas."));
    dirLayout->addWidget(directories);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(add);
    buttons->addWidget(remove);
    buttons->addStretch();
    dirLayout->addLayout(buttons);
    layout->addWidget(dirGroup);

    auto* browse = new QPushButton("Procurar...");
    auto* open   = new QPushButton("Abrir");
    connect(browse, &QPushButton::clicked, this, [this]
    {
        const QString dir = QFileDialog::getExistingDirectory(this, "Selecionar Diretório das Capas", coversDirectory->text());
        if (!dir.isEmpty()) coversDirectory->setText(dir);
    });
    connect(open, &QPushButton::clicked, this, [this]
    {
        QDir().mkpath(coversDirectory->text());
        QDesktopServices::openUrl(QUrl::fromLocalFile(coversDirectory->text()));
    });

    auto* coverGroup = new QGroupBox("Capas");
    auto* coverLayout = new QVBoxLayout(coverGroup);
    coverLayout->addWidget(hint("Imagens com o mesmo nome do título ou do arquivo do jogo "
                                "(ex.: \"Super Mario Bros..png\") são usadas como capa."));
    auto* row = new QHBoxLayout;
    row->addWidget(coversDirectory);
    row->addWidget(browse);
    row->addWidget(open);
    coverLayout->addLayout(row);
    layout->addWidget(coverGroup);
}

QIcon GameListSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::GameList); }

void GameListSettingsPage::addDirectory(const QString& path, bool recursive)
{
    const int row = directories->rowCount();
    directories->insertRow(row);
    directories->setItem(row, 0, new QTableWidgetItem(path));

    auto* check = new QTableWidgetItem;
    check->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    check->setCheckState(recursive ? Qt::Checked : Qt::Unchecked);
    directories->setItem(row, 1, check);
}

void GameListSettingsPage::load(const AppSettings::Values& v)
{
    directories->setRowCount(0);
    for (const auto& dir : v.gameList.directories)
        addDirectory(dir.path, dir.recursive);
    coversDirectory->setText(v.gameList.coversDirectory);
}

void GameListSettingsPage::save(AppSettings::Values& v) const
{
    v.gameList.directories.clear();
    for (int row = 0; row < directories->rowCount(); row++)
        v.gameList.directories.append({ directories->item(row, 0)->text(),
                                        directories->item(row, 1)->checkState() == Qt::Checked });
    v.gameList.coversDirectory = coversDirectory->text();
}

// Emulação

EmulationSettingsPage::EmulationSettingsPage(QWidget* parent)
    : SettingsPage(parent)
    , limitSpeed(new QCheckBox("Limitar à velocidade do console (60,1 quadros por segundo)"))
    , fastForward(new QComboBox)
{
    fastForward->addItem("2x", 2);
    fastForward->addItem("3x", 3);
    fastForward->addItem("4x", 4);
    fastForward->addItem("5x", 5);
    fastForward->addItem("Sem limite", 0);

    auto* layout = pageLayout(this);
    QFormLayout* speed = addGroup(layout, "Velocidade");
    speed->addRow(limitSpeed);
    speed->addRow("Avanço rápido:", fastForward);

    QFormLayout* console = addGroup(layout, "Console");
    console->addRow("Região:", new QLabel("NTSC (América do Norte / Japão)"));
    console->addRow("Mappers suportados:", new QLabel("0 (NROM)"));
    layout->addStretch();
}

QIcon EmulationSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Emulation); }

void EmulationSettingsPage::load(const AppSettings::Values& v)
{
    limitSpeed->setChecked(v.emulation.limitSpeed);
    const int index = fastForward->findData(v.emulation.fastForwardSpeed);
    fastForward->setCurrentIndex(index >= 0 ? index : 1);
}

void EmulationSettingsPage::save(AppSettings::Values& v) const
{
    v.emulation.limitSpeed       = limitSpeed->isChecked();
    v.emulation.fastForwardSpeed = fastForward->currentData().toInt();
}

// Gráficos

GraphicsSettingsPage::GraphicsSettingsPage(QWidget* parent)
    : SettingsPage(parent)
    , aspect(new QComboBox)
    , integerScaling(new QCheckBox("Escala inteira (pixels uniformes)"))
    , smoothFiltering(new QCheckBox("Suavização bilinear"))
    , cropOverscan(new QCheckBox("Recortar overscan (8 linhas em cima e embaixo)"))
{
    aspect->addItems({ "4:3 (TV)", "8:7 (pixel do NES)", "1:1 (pixels quadrados)", "Esticar para a janela" });

    auto* layout = pageLayout(this);
    QFormLayout* display = addGroup(layout, "Exibição");
    display->addRow("Proporção:", aspect);
    display->addRow(integerScaling);
    display->addRow(smoothFiltering);
    display->addRow(cropOverscan);
    layout->addStretch();
}

QIcon GraphicsSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Graphics); }

void GraphicsSettingsPage::load(const AppSettings::Values& v)
{
    aspect->setCurrentIndex(int(v.graphics.aspect));
    integerScaling->setChecked(v.graphics.integerScaling);
    smoothFiltering->setChecked(v.graphics.smoothFiltering);
    cropOverscan->setChecked(v.graphics.cropOverscan);
}

void GraphicsSettingsPage::save(AppSettings::Values& v) const
{
    v.graphics.aspect          = AppSettings::AspectRatio(aspect->currentIndex());
    v.graphics.integerScaling  = integerScaling->isChecked();
    v.graphics.smoothFiltering = smoothFiltering->isChecked();
    v.graphics.cropOverscan    = cropOverscan->isChecked();
}

// Exibição na tela

OsdSettingsPage::OsdSettingsPage(QWidget* parent)
    : SettingsPage(parent)
    , showFps(new QCheckBox("Mostrar quadros por segundo"))
    , showSpeed(new QCheckBox("Mostrar velocidade da emulação"))
    , showMessages(new QCheckBox("Mostrar mensagens (pausa, capturas de tela...)"))
{
    auto* layout = pageLayout(this);
    QFormLayout* osd = addGroup(layout, "Informações sobre o jogo");
    osd->addRow(showFps);
    osd->addRow(showSpeed);
    osd->addRow(showMessages);
    layout->addStretch();
}

QIcon OsdSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Osd); }

void OsdSettingsPage::load(const AppSettings::Values& v)
{
    showFps->setChecked(v.osd.showFps);
    showSpeed->setChecked(v.osd.showSpeed);
    showMessages->setChecked(v.osd.showMessages);
}

void OsdSettingsPage::save(AppSettings::Values& v) const
{
    v.osd.showFps      = showFps->isChecked();
    v.osd.showSpeed    = showSpeed->isChecked();
    v.osd.showMessages = showMessages->isChecked();
}

// Áudio

AudioSettingsPage::AudioSettingsPage(QWidget* parent)
    : SettingsPage(parent)
    , enabled(new QCheckBox("Habilitar áudio"))
    , volume(new QSlider(Qt::Horizontal))
    , volumeLabel(new QLabel)
    , muteOnFastForward(new QCheckBox("Silenciar durante o avanço rápido"))
{
    volume->setRange(0, 100);
    volumeLabel->setMinimumWidth(40);
    connect(volume, &QSlider::valueChanged, this, [this](int value) { volumeLabel->setText(QString("%1%").arg(value)); });

    auto* volumeRow = new QHBoxLayout;
    volumeRow->addWidget(volume);
    volumeRow->addWidget(volumeLabel);

    auto* layout = pageLayout(this);
    QFormLayout* output = addGroup(layout, "Saída");
    output->addRow(enabled);
    output->addRow("Volume:", volumeRow);
    output->addRow(muteOnFastForward);
    output->addRow("Formato:", new QLabel("44 100 Hz, 16 bits, mono (SDL2)"));
    layout->addStretch();
}

QIcon AudioSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Audio); }

void AudioSettingsPage::load(const AppSettings::Values& v)
{
    enabled->setChecked(v.audio.enabled);
    volume->setValue(v.audio.volume);
    volumeLabel->setText(QString("%1%").arg(v.audio.volume));
    muteOnFastForward->setChecked(v.audio.muteOnFastForward);
}

void AudioSettingsPage::save(AppSettings::Values& v) const
{
    v.audio.enabled           = enabled->isChecked();
    v.audio.volume            = volume->value();
    v.audio.muteOnFastForward = muteOnFastForward->isChecked();
}

// Controles

ControllerSettingsPage::ControllerSettingsPage(const EmuThread* emuThread, QWidget* parent)
    : SettingsPage(parent)
    , emu(emuThread)
    , port2Enabled(new QCheckBox("Conectar o controle 2"))
{
    auto* tabs = new QTabWidget;
    for (int port = 0; port < AppSettings::PORT_COUNT; port++)
    {
        auto* tab = new QWidget;
        auto* column = new QVBoxLayout(tab);
        if (port == 1) column->addWidget(port2Enabled);

        gamepadStatus[port] = new QLabel;
        column->addWidget(gamepadStatus[port]);

        QGridLayout* grid = bindingGrid();
        for (int b = 0; b < AppSettings::BUTTON_COUNT; b++)
        {
            keys[port][b] = new KeyBindButton;
            pads[port][b] = new GamepadBindButton(anyGamepad(emu));
            grid->addWidget(new QLabel(AppSettings::buttonName(b) + ":"), b + 1, 0);
            grid->addWidget(keys[port][b], b + 1, 1);
            grid->addWidget(pads[port][b], b + 1, 2);
        }
        column->addLayout(grid);

        stickAsDpad[port] = new QCheckBox("Usar o analógico esquerdo como direcional");
        column->addWidget(stickAsDpad[port]);
        column->addStretch();
        tabs->addTab(tab, themedIcon({ "input-gamepad", "input-gaming" }), QString("Porta %1").arg(port + 1));
    }

    auto* layout = pageLayout(this);
    layout->addWidget(hint("Controle padrão do NES. Clique em um campo e pressione a tecla ou o controle do "
                           "gamepad desejado (Delete remove a associação, Esc cancela). Teclado e gamepad "
                           "valem juntos: o primeiro gamepad conectado vai para a porta 1 e o segundo, para a porta 2."));
    layout->addWidget(tabs);

    // Gamepads podem ser conectados com a janela aberta
    auto* refresh = new QTimer(this);
    connect(refresh, &QTimer::timeout, this, &ControllerSettingsPage::updateGamepadStatus);
    refresh->start(500);
    updateGamepadStatus();
}

QIcon ControllerSettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Controllers); }

void ControllerSettingsPage::updateGamepadStatus()
{
    for (int port = 0; port < AppSettings::PORT_COUNT; port++)
    {
        const QString name = emu ? emu->gamepadName(port) : QString();
        gamepadStatus[port]->setText(name.isEmpty() ? "Gamepad: nenhum conectado nesta porta"
                                                    : "Gamepad: " + name);
    }
}

void ControllerSettingsPage::load(const AppSettings::Values& v)
{
    for (int port = 0; port < AppSettings::PORT_COUNT; port++)
    {
        for (int b = 0; b < AppSettings::BUTTON_COUNT; b++)
        {
            keys[port][b]->setKey(v.controllers.keys[port][b]);
            pads[port][b]->setControl(v.controllers.gamepads[port].buttons[b]);
        }
        stickAsDpad[port]->setChecked(v.controllers.gamepads[port].stickAsDpad);
    }
    port2Enabled->setChecked(v.controllers.port2Enabled);
}

void ControllerSettingsPage::save(AppSettings::Values& v) const
{
    for (int port = 0; port < AppSettings::PORT_COUNT; port++)
    {
        for (int b = 0; b < AppSettings::BUTTON_COUNT; b++)
        {
            v.controllers.keys[port][b] = keys[port][b]->key();
            v.controllers.gamepads[port].buttons[b] = pads[port][b]->control();
        }
        v.controllers.gamepads[port].stickAsDpad = stickAsDpad[port]->isChecked();
    }
    v.controllers.port2Enabled = port2Enabled->isChecked();
}

// Teclas de atalho

HotkeySettingsPage::HotkeySettingsPage(const EmuThread* emu, QWidget* parent)
    : SettingsPage(parent)
{
    auto* layout = pageLayout(this);
    auto* group = new QGroupBox("Durante o jogo");
    QGridLayout* grid = bindingGrid();
    for (int h = 0; h < int(AppSettings::Hotkey::Count); h++)
    {
        keys[h] = new KeyBindButton;
        pads[h] = new GamepadBindButton(anyGamepad(emu));
        grid->addWidget(new QLabel(AppSettings::hotkeyName(AppSettings::Hotkey(h)) + ":"), h + 1, 0);
        grid->addWidget(keys[h], h + 1, 1);
        grid->addWidget(pads[h], h + 1, 2);
    }
    group->setLayout(grid);
    layout->addWidget(group);
    layout->addWidget(hint("Esc sempre sai da tela cheia. Os atalhos do gamepad valem em qualquer gamepad "
                           "conectado, e um controle pode servir ao mesmo tempo a um botão do NES e a um atalho."));
    layout->addStretch();
}

QIcon HotkeySettingsPage::icon() const { return SettingsWindow::pageIcon(SettingsWindow::Page::Hotkeys); }

void HotkeySettingsPage::load(const AppSettings::Values& v)
{
    for (int h = 0; h < int(AppSettings::Hotkey::Count); h++)
    {
        keys[h]->setKey(v.hotkeys[h]);
        pads[h]->setControl(v.gamepadHotkeys[h]);
    }
}

void HotkeySettingsPage::save(AppSettings::Values& v) const
{
    for (int h = 0; h < int(AppSettings::Hotkey::Count); h++)
    {
        v.hotkeys[h]        = keys[h]->key();
        v.gamepadHotkeys[h] = pads[h]->control();
    }
}
