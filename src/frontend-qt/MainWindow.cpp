#include "frontend-qt/MainWindow.h"
#include "frontend-qt/AppIcon.h"
#include "frontend-qt/DisplayWidget.h"
#include "frontend-qt/EmuThread.h"
#include "frontend-qt/GameListModel.h"
#include "frontend-qt/GameListWidget.h"
#include "frontend-qt/GamePropertiesDialog.h"
#include "frontend-qt/Icons.h"
#include "frontend-common/Version.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>
#include <QToolBar>
#include <QUrl>

namespace
{
    const QString WINDOW_TITLE = QString(NESKTOP_NAME " v" NESKTOP_VERSION);

    QPalette fusionPalette(bool dark)
    {
        if (!dark) return QStyleFactory::create("Fusion")->standardPalette();

        QPalette p;
        const QColor window(45, 45, 48), base(30, 30, 32), text(230, 230, 230), disabled(120, 120, 120);
        const QColor highlight(42, 110, 200);
        p.setColor(QPalette::Window, window);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, window);
        p.setColor(QPalette::ToolTipBase, base);
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::PlaceholderText, disabled);
        p.setColor(QPalette::Button, window);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::red);
        p.setColor(QPalette::Link, highlight.lighter());
        p.setColor(QPalette::Highlight, highlight);
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::Disabled, QPalette::Text, disabled);
        p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
        p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
        return p;
    }

    // Texto do atalho exibido no menu (sem registrar QShortcut: as teclas são tratadas no filtro)
    QString withKey(const QString& text, int key)
    {
        return key ? text + "\t" + AppSettings::keyName(key) : text;
    }
}

MainWindow::MainWindow(AppSettings& appSettings, QWidget* parent)
    : QMainWindow(parent)
    , settings(appSettings)
    , emu(new EmuThread(this))
    , central(new QStackedWidget(this))
    , games(new GameListWidget(this))
    , display(new DisplayWidget(this))
{
    systemStyle   = QApplication::style()->name();
    systemPalette = QApplication::palette();

    setWindowTitle(WINDOW_TITLE);
    setAcceptDrops(true);
    resize(1050, 700);

    central->addWidget(games);
    central->addWidget(display);
    setCentralWidget(central);
    display->installEventFilter(this);

    createActions();
    createMenus();
    createToolBar();
    createStatusBar();
    connectEmulation();

    connect(games, &GameListWidget::gameActivated, this, &MainWindow::startGame);
    connect(games, &GameListWidget::selectionChanged, this, &MainWindow::updateActions);
    connect(games, &GameListWidget::contextMenuRequested, this, &MainWindow::showGameContextMenu);
    connect(&settings, &AppSettings::changed, this, &MainWindow::applySettings);

    restoreGeometry(settings.windowGeometry());
    applySettings();
    emu->start();
    updateActions();
}

MainWindow::~MainWindow()
{
    // A thread é encerrada antes dos widgets que recebem seus sinais
    disconnect(emu, nullptr, this, nullptr);
    delete emu;
}

// Montagem da janela

void MainWindow::createActions()
{
    startFileAction = new QAction(themedIcon({ "document-open" }), "Iniciar &Arquivo...", this);
    startFileAction->setShortcut(QKeySequence::Open);
    connect(startFileAction, &QAction::triggered, this, &MainWindow::openFile);

    pauseAction = new QAction(themedIcon({ "media-playback-pause" }), "&Pausar", this);
    pauseAction->setCheckable(true);
    connect(pauseAction, &QAction::triggered, this, &MainWindow::togglePause);

    resetAction = new QAction(themedIcon({ "view-refresh", "system-reboot" }), "&Reiniciar", this);
    connect(resetAction, &QAction::triggered, this, [this] { emu->resetGame(); display->showMessage("Jogo reiniciado"); });

    closeGameAction = new QAction(themedIcon({ "media-playback-stop", "process-stop" }), "&Fechar Jogo", this);
    connect(closeGameAction, &QAction::triggered, this, &MainWindow::stopGame);

    fullscreenAction = new QAction(themedIcon({ "view-fullscreen" }), "&Tela Cheia", this);
    connect(fullscreenAction, &QAction::triggered, this, &MainWindow::toggleFullscreen);

    screenshotAction = new QAction(themedIcon({ "camera-photo", "applets-screenshooter" }), "&Captura de Tela", this);
    connect(screenshotAction, &QAction::triggered, this, &MainWindow::takeScreenshot);

    settingsAction = new QAction(themedIcon({ "configure", "preferences-system" }), "C&onfigurações", this);
    connect(settingsAction, &QAction::triggered, this, [this] { openSettings(SettingsWindow::Page::Interface); });

    exitAction = new QAction(themedIcon({ "application-exit" }), "S&air", this);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    propertiesAction = new QAction(themedIcon({ "document-properties" }), "Propriedades do &Jogo", this);
    connect(propertiesAction, &QAction::triggered, this, &MainWindow::showGameProperties);

    const std::pair<SettingsWindow::Page, QString> pageItems[] =
    {
        { SettingsWindow::Page::Interface,   "&Interface" },
        { SettingsWindow::Page::GameList,    "Lista de &Jogos" },
        { SettingsWindow::Page::Emulation,   "&Emulação" },
        { SettingsWindow::Page::Graphics,    "&Gráficos" },
        { SettingsWindow::Page::Osd,         "E&xibição na Tela" },
        { SettingsWindow::Page::Audio,       "Á&udio" },
        { SettingsWindow::Page::Controllers, "&Controles" },
        { SettingsWindow::Page::Hotkeys,     "&Teclas de Atalho" },
    };
    for (const auto& [page, text] : pageItems)
    {
        auto* action = new QAction(SettingsWindow::pageIcon(page), text, this);
        connect(action, &QAction::triggered, this, [this, page] { openSettings(page); });
        pageActions.insert(page, action);
    }

    addDirectoryAction = new QAction(themedIcon({ "folder-new", "list-add" }), "Adicionar &Diretório dos Jogos...", this);
    connect(addDirectoryAction, &QAction::triggered, this, &MainWindow::addGameDirectory);

    scanNewAction = new QAction(themedIcon({ "edit-find", "system-search" }), "E&scanear por Novos Jogos", this);
    connect(scanNewAction, &QAction::triggered, this, [this] { refreshGameList(false); });

    rescanAllAction = new QAction(themedIcon({ "view-refresh" }), "&Re-Escanear Todos os Jogos", this);
    connect(rescanAllAction, &QAction::triggered, this, [this] { refreshGameList(true); });

    // Barra de ferramentas da lista
    auto* viewGroup = new QActionGroup(this);
    listViewAction = new QAction(themedIcon({ "view-list-details", "view-list-text" }), "Lista", viewGroup);
    gridViewAction = new QAction(themedIcon({ "view-list-icons", "view-grid" }), "Grade", viewGroup);
    for (QAction* action : { listViewAction, gridViewAction })
        action->setCheckable(true);

    showTitlesAction = new QAction(themedIcon({ "tag", "bookmark-new" }), "Mostrar Títulos na Grade", this);
    showTitlesAction->setCheckable(true);

    showListCoversAction = new QAction(themedIcon({ "view-preview", "image-x-generic" }), "Mostrar Capas na Lista", this);
    showListCoversAction->setCheckable(true);

    auto saveView = [this]
    {
        AppSettings::Values v = settings.values();
        v.gameList.view           = listViewAction->isChecked() ? AppSettings::GameListView::List : AppSettings::GameListView::Grid;
        v.gameList.showTitles     = showTitlesAction->isChecked();
        v.gameList.showListCovers = showListCoversAction->isChecked();
        settings.setValues(v);
    };
    for (QAction* action : { listViewAction, gridViewAction, showTitlesAction, showListCoversAction })
        connect(action, &QAction::triggered, this, saveView);
}

void MainWindow::createMenus()
{
    QMenu* system = menuBar()->addMenu("&Sistema");
    system->addAction(startFileAction);
    system->addSeparator();
    for (QAction* action : { pauseAction, resetAction, closeGameAction })
        system->addAction(action);
    system->addSeparator();
    system->addAction(fullscreenAction);
    system->addAction(screenshotAction);
    system->addSeparator();
    system->addAction(settingsAction);
    system->addAction(exitAction);

    QMenu* config = menuBar()->addMenu("Confi&gurações");
    config->addAction(propertiesAction);
    config->addSeparator();
    for (auto page : { SettingsWindow::Page::Interface, SettingsWindow::Page::GameList, SettingsWindow::Page::Emulation,
                       SettingsWindow::Page::Graphics, SettingsWindow::Page::Osd, SettingsWindow::Page::Audio })
        config->addAction(pageActions[page]);
    config->addSeparator();
    config->addAction(pageActions[SettingsWindow::Page::Controllers]);
    config->addAction(pageActions[SettingsWindow::Page::Hotkeys]);
    config->addSeparator();
    config->addAction(addDirectoryAction);
    config->addAction(scanNewAction);
    config->addAction(rescanAllAction);
}

void MainWindow::createToolBar()
{
    toolBar = addToolBar("Lista de Jogos");
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    toolBar->setIconSize(QSize(16, 16));
    toolBar->toggleViewAction()->setEnabled(false);
    for (QAction* action : { listViewAction, gridViewAction, showTitlesAction, showListCoversAction })
        toolBar->addAction(action);

    auto* spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(spacer);

    search = new QLineEdit;
    search->setPlaceholderText("Procurar...");
    search->setClearButtonEnabled(true);
    search->setMaximumWidth(160);
    connect(search, &QLineEdit::textChanged, games, &GameListWidget::setFilter);
    toolBar->addWidget(search);
}

void MainWindow::createStatusBar()
{
    statusLeft  = new QLabel;
    statusRight = new QLabel;
    statusBar()->addWidget(statusLeft, 1);
    statusBar()->addPermanentWidget(statusRight);
}

void MainWindow::connectEmulation()
{
    connect(emu, &EmuThread::gameStarted,        this, &MainWindow::onGameStarted);
    connect(emu, &EmuThread::gameStopped,        this, &MainWindow::onGameStopped);
    connect(emu, &EmuThread::startFailed,        this, &MainWindow::onStartFailed);
    connect(emu, &EmuThread::pausedChanged,      this, &MainWindow::onPausedChanged);
    connect(emu, &EmuThread::performanceUpdated, this, &MainWindow::onPerformance);
    connect(emu, &EmuThread::gamepadChanged,     this, &MainWindow::onGamepadChanged);
    connect(emu, &EmuThread::gamepadHotkey,      this, &MainWindow::onGamepadHotkey);
    connect(emu, &EmuThread::frameReady,         display, &DisplayWidget::setFrame);
}

// Configurações

void MainWindow::applySettings()
{
    const AppSettings::Values& v = settings.values();
    applyTheme(v.ui.theme);

    listViewAction->setChecked(v.gameList.view == AppSettings::GameListView::List);
    gridViewAction->setChecked(v.gameList.view == AppSettings::GameListView::Grid);
    showTitlesAction->setChecked(v.gameList.showTitles);
    showListCoversAction->setChecked(v.gameList.showListCovers);
    games->setView(v.gameList.view);
    games->setShowTitles(v.gameList.showTitles);
    games->setShowListCovers(v.gameList.showListCovers);
    games->setCoversDirectory(v.gameList.coversDirectory);
    if (v.gameList.directories != scannedDirectories)
        refreshGameList(false);

    DisplayWidget::Options options;
    options.aspect          = v.graphics.aspect;
    options.integerScaling  = v.graphics.integerScaling;
    options.smoothFiltering = v.graphics.smoothFiltering;
    options.cropOverscan    = v.graphics.cropOverscan;
    options.showFps         = v.osd.showFps;
    options.showSpeed       = v.osd.showSpeed;
    options.showMessages    = v.osd.showMessages;
    display->setOptions(options);

    EmuThread::Config config;
    config.limitSpeed        = v.emulation.limitSpeed;
    config.fastForwardSpeed  = v.emulation.fastForwardSpeed;
    config.audioEnabled      = v.audio.enabled;
    config.volume            = v.audio.volume;
    config.muteOnFastForward = v.audio.muteOnFastForward;
    config.port2Enabled      = v.controllers.port2Enabled;
    config.gamepadBindings   = v.controllers.gamepads;
    config.gamepadHotkeys.assign(v.gamepadHotkeys.begin(), v.gamepadHotkeys.end());
    emu->applyConfig(config);

    using H = AppSettings::Hotkey;
    pauseAction->setText(withKey("&Pausar", v.hotkeys[int(H::Pause)]));
    resetAction->setText(withKey("&Reiniciar", v.hotkeys[int(H::Reset)]));
    closeGameAction->setText(withKey("&Fechar Jogo", v.hotkeys[int(H::CloseGame)]));
    fullscreenAction->setText(withKey("&Tela Cheia", v.hotkeys[int(H::Fullscreen)]));
    screenshotAction->setText(withKey("&Captura de Tela", v.hotkeys[int(H::Screenshot)]));

    updateControllers();
    updateActions();
}

void MainWindow::applyTheme(AppSettings::Theme theme)
{
    if (theme == AppSettings::Theme::System)
    {
        QApplication::setStyle(QStyleFactory::create(systemStyle));
        QApplication::setPalette(systemPalette);
    }
    else
    {
        QApplication::setStyle(QStyleFactory::create("Fusion"));
        QApplication::setPalette(fusionPalette(theme == AppSettings::Theme::FusionDark));
    }
    updateWindowIcon();
}

// Ícone da janela (principal e diálogos) e tema de ícones acompanham a paleta
void MainWindow::updateWindowIcon()
{
    IconTheme::update(QApplication::palette());
    const QIcon icon = AppIcon::forPalette(QApplication::palette());
    QApplication::setWindowIcon(icon);
    setWindowIcon(icon);
}

void MainWindow::openSettings(SettingsWindow::Page page)
{
    SettingsWindow window(settings, emu, this);
    window.showPage(page);
    window.exec();
}

// Lista de jogos

void MainWindow::refreshGameList(bool full)
{
    std::vector<GameList::Directory> dirs;
    for (const auto& dir : settings.values().gameList.directories)
        dirs.push_back({ dir.path.toStdString(), dir.recursive });
    scannedDirectories = settings.values().gameList.directories;

    QApplication::setOverrideCursor(Qt::WaitCursor);
    gameList.setDirectories(dirs);
    gameList.scan(full);
    games->setGames(gameList.entries());
    QApplication::restoreOverrideCursor();
    updateStatus();
}

void MainWindow::addGameDirectory()
{
    const QString dir = QFileDialog::getExistingDirectory(this, "Selecionar Diretório dos Jogos");
    if (dir.isEmpty()) return;

    const bool recursive = QMessageBox::question(this, "Adicionar Diretório",
        "Procurar jogos também nos subdiretórios?") == QMessageBox::Yes;

    AppSettings::Values v = settings.values();
    for (const auto& existing : v.gameList.directories)
        if (existing.path == dir) return;
    v.gameList.directories.append({ dir, recursive });
    settings.setValues(v);
}

void MainWindow::openFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Iniciar Arquivo", QString(),
                                                      "ROMs do NES (*.nes);;Todos os arquivos (*)");
    if (!path.isEmpty()) startGame(path);
}

void MainWindow::showGameContextMenu(const QString& path, const QPoint& position)
{
    const GameEntry* game = games->game(path);
    if (!game) return;

    QMenu menu(this);
    QAction* start = menu.addAction(themedIcon({ "media-playback-start" }), "Iniciar");
    QFont bold = start->font();
    bold.setBold(true);
    start->setFont(bold);
    connect(start, &QAction::triggered, this, [this, path] { startGame(path); });

    menu.addAction(themedIcon({ "document-properties" }), "Propriedades do Jogo...", this, [this, game]
    {
        GamePropertiesDialog(*game, games->coverFile(*game), this).exec();
    });
    menu.addSeparator();
    menu.addAction(themedIcon({ "insert-image", "image-x-generic" }), "Definir Capa...", this, [this, path] { setCoverImage(path); });
    QAction* removeCover = menu.addAction(themedIcon({ "edit-delete" }), "Remover Capa", this, [this, path] { removeCoverImage(path); });
    removeCover->setEnabled(!games->coverFile(*game).isEmpty());
    menu.addSeparator();
    menu.addAction(themedIcon({ "document-open-folder", "folder-open" }), "Abrir Pasta do Arquivo", this, [path]
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    });
    menu.exec(position);
}

// Copia a imagem para a pasta de capas com o nome do título
void MainWindow::setCoverImage(const QString& path)
{
    const GameEntry* game = games->game(path);
    if (!game) return;

    const QString image = QFileDialog::getOpenFileName(this, "Definir Capa", QString(),
                                                       "Imagens (*.png *.jpg *.jpeg *.webp *.bmp)");
    if (image.isEmpty()) return;

    removeCoverImage(path);
    const QDir dir(settings.values().gameList.coversDirectory);
    dir.mkpath(".");
    const QString target = dir.filePath(GameListModel::coverBaseName(QString::fromStdString(game->title)) +
                                        "." + QFileInfo(image).suffix().toLower());
    if (!QFile::copy(image, target))
        QMessageBox::warning(this, "Definir Capa", "Não foi possível copiar a imagem para:\n" + target);
    games->refreshCover(path);
}

void MainWindow::removeCoverImage(const QString& path)
{
    const GameEntry* game = games->game(path);
    if (!game) return;
    for (QString file = games->coverFile(*game); !file.isEmpty(); file = games->coverFile(*game))
        if (!QFile::remove(file)) break;
    games->refreshCover(path);
}

void MainWindow::showGameProperties()
{
    const GameEntry* game = running ? &currentGame : games->selectedGame();
    if (game) GamePropertiesDialog(*game, games->coverFile(*game), this).exec();
}

// Jogo em execução

void MainWindow::startGame(const QString& path)
{
    const GameEntry* known = games->game(path);
    currentGame = known ? *known : GameList::inspect(path.toStdString());
    emu->startGame(path);
}

void MainWindow::togglePause()
{
    if (running) emu->setPaused(!paused);
}

void MainWindow::stopGame()
{
    if (!running) return;
    if (settings.values().ui.confirmCloseGame &&
        QMessageBox::question(this, "Fechar Jogo", "Deseja fechar o jogo em execução?") != QMessageBox::Yes)
        return;
    emu->stopGame();
}

void MainWindow::toggleFullscreen()
{
    const bool fullscreen = !isFullScreen();
    menuBar()->setVisible(!fullscreen);
    statusBar()->setVisible(!fullscreen);
    if (fullscreen) showFullScreen();
    else            showNormal();

    const bool hideCursor = fullscreen && running && settings.values().ui.hideCursorInFullscreen;
    display->setCursor(hideCursor ? Qt::BlankCursor : Qt::ArrowCursor);
}

void MainWindow::takeScreenshot()
{
    if (!running || display->frame().isNull()) return;

    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/Nesktop");
    dir.mkpath(".");
    const QString file = dir.filePath(GameListModel::coverBaseName(QString::fromStdString(currentGame.title)) + " " +
                                      QDateTime::currentDateTime().toString("yyyy-MM-dd HH-mm-ss") + ".png");
    if (display->frame().save(file)) display->showMessage("Captura salva: " + QFileInfo(file).fileName());
    else                             display->showMessage("Falha ao salvar a captura de tela");
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == display && running)
    {
        switch (event->type())
        {
            case QEvent::ShortcutOverride:      // Teclas do jogo não disparam atalhos de menu
                event->accept();
                return true;
            case QEvent::KeyPress:
                return handleKey(static_cast<QKeyEvent*>(event), true);
            case QEvent::KeyRelease:
                return handleKey(static_cast<QKeyEvent*>(event), false);
            case QEvent::FocusOut:
                heldKeys.clear();
                updateControllers();
                emu->setFastForward(false);
                break;
            default:
                break;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::handleKey(QKeyEvent* event, bool pressed)
{
    if (event->isAutoRepeat()) return true;
    const int key = event->key();
    const auto& hotkeys = settings.values().hotkeys;
    using H = AppSettings::Hotkey;

    if (pressed) heldKeys.insert(key);
    else         heldKeys.remove(key);
    updateControllers();

    if (pressed && key == Qt::Key_Escape && isFullScreen())
    {
        toggleFullscreen();
        return true;
    }

    for (int h = 0; h < int(H::Count); h++)
        if (hotkeys[h] && key == hotkeys[h])
        {
            triggerHotkey(H(h), pressed);
            break;
        }
    return true;
}

// Ação de um atalho, venha do teclado ou do gamepad
void MainWindow::triggerHotkey(AppSettings::Hotkey hotkey, bool pressed)
{
    using H = AppSettings::Hotkey;
    if (hotkey == H::FastForward)
    {
        emu->setFastForward(pressed);
        return;
    }
    if (!pressed) return;

    switch (hotkey)
    {
        case H::Pause:      togglePause();          break;
        case H::Reset:      resetAction->trigger(); break;
        case H::Fullscreen: toggleFullscreen();     break;
        case H::CloseGame:  stopGame();             break;
        case H::Screenshot: takeScreenshot();       break;
        default:                                    break;
    }
}

// Teclas pressionadas -> estado dos dois controles
void MainWindow::updateControllers()
{
    const auto& keys = settings.values().controllers.keys;
    for (int port = 0; port < AppSettings::PORT_COUNT; port++)
    {
        uint8_t state = 0x00;
        for (int b = 0; b < AppSettings::BUTTON_COUNT; b++)
            if (keys[port][b] && heldKeys.contains(keys[port][b]))
                state |= uint8_t(1 << b);
        emu->setButtons(port, state);
    }
}

void MainWindow::onGameStarted(const QString&)
{
    running = true;
    paused = false;
    display->clearFrame();
    central->setCurrentWidget(display);
    toolBar->hide();
    display->setFocus();
    if (settings.values().ui.startFullscreen && !isFullScreen())
        toggleFullscreen();
    updateActions();
    updateStatus();
}

void MainWindow::onGameStopped()
{
    running = false;
    paused = autoPaused = false;
    heldKeys.clear();
    if (isFullScreen()) toggleFullscreen();
    display->clearFrame();
    central->setCurrentWidget(games);
    toolBar->show();
    updateActions();
    updateStatus();
}

void MainWindow::onStartFailed(const QString& path, const QString& error)
{
    QString reason = error;
    if (!reason.isEmpty()) reason[0] = reason[0].toUpper();
    QMessageBox::critical(this, "Não foi possível iniciar o jogo",
                          QString("%1\n\n%2.").arg(QFileInfo(path).fileName(), reason));
}

void MainWindow::onPausedChanged(bool value)
{
    paused = value;
    display->setPaused(paused);
    updateActions();
    updateStatus();
}

void MainWindow::onPerformance(double fps, double speedPercent)
{
    display->setPerformance(fps, speedPercent);
    statusRight->setText(QString("FPS: %1 | Velocidade: %2%").arg(fps, 0, 'f', 1).arg(int(speedPercent + 0.5)));
}

void MainWindow::onGamepadChanged(int port, const QString& name, bool connected)
{
    QString text = connected ? QString("Controle %1 conectado: %2").arg(port + 1).arg(name)
                             : QString("Controle %1 desconectado: %2").arg(port + 1).arg(name);
    if (connected && port == 1 && !settings.values().controllers.port2Enabled)
        text += " (porta 2 desativada nas configurações)";

    if (running) display->showMessage(text);
    else         statusBar()->showMessage(text, 5000);
}

// Atalhos do gamepad: só durante o jogo e sem diálogo aberto (ex.: capturando um botão)
void MainWindow::onGamepadHotkey(int hotkey, bool pressed)
{
    if (hotkey < 0 || hotkey >= int(AppSettings::Hotkey::Count)) return;
    const bool blocked = !running || QApplication::activeModalWidget() != nullptr;
    if (blocked && !(hotkey == int(AppSettings::Hotkey::FastForward) && !pressed))
        return;     // Soltar o avanço rápido sempre passa, para ele não ficar preso
    triggerHotkey(AppSettings::Hotkey(hotkey), pressed);
}

void MainWindow::updateActions()
{
    for (QAction* action : { pauseAction, resetAction, closeGameAction, fullscreenAction, screenshotAction })
        action->setVisible(running);
    pauseAction->setChecked(paused);
    propertiesAction->setEnabled(running || games->selectedGame());

    const bool grid = gridViewAction->isChecked();
    showTitlesAction->setEnabled(grid);
    showListCoversAction->setEnabled(!grid);
}

void MainWindow::updateStatus()
{
    const QString title = QString::fromStdString(currentGame.title);
    setWindowTitle(running ? QString("%1 - %2").arg(WINDOW_TITLE, title) : WINDOW_TITLE);

    if (running)
        statusLeft->setText(paused ? title + " (pausado)" : title);
    else
    {
        const size_t count = gameList.entries().size();
        statusLeft->setText(count == 1 ? "1 jogo" : QString("%1 jogos").arg(count));
        statusRight->clear();
    }
}

void MainWindow::changeEvent(QEvent* event)
{
    // A paleta mudou (tema do Nesktop ou esquema de cores do sistema): ícone acompanha
    if (event->type() == QEvent::PaletteChange)
    {
        if (settings.values().ui.theme == AppSettings::Theme::System)
            systemPalette = QApplication::palette();
        updateWindowIcon();
    }

    if (event->type() == QEvent::ActivationChange && running && settings.values().ui.pauseOnFocusLoss)
    {
        if (!isActiveWindow() && !paused)
        {
            autoPaused = true;
            emu->setPaused(true);
        }
        else if (isActiveWindow() && autoPaused)
        {
            autoPaused = false;
            emu->setPaused(false);
        }
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (isFullScreen()) toggleFullscreen();
    settings.setWindowGeometry(saveGeometry());
    emu->stopGame();
    event->accept();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.size() == 1 && urls.first().isLocalFile())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event)
{
    startGame(event->mimeData()->urls().first().toLocalFile());
}
