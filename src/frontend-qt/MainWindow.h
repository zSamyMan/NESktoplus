#pragma once
#include <QMainWindow>
#include <QMap>
#include <QPalette>
#include <QSet>

#include "frontend-common/GameList.h"
#include "frontend-qt/AppSettings.h"
#include "frontend-qt/SettingsWindow.h"

class QAction;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QToolBar;
class DisplayWidget;
class EmuThread;
class GameListWidget;

// Janela principal: lista de jogos quando ocioso, tela do jogo durante a emulação
class MainWindow : public QMainWindow
{
    Q_OBJECT

    public:
        explicit MainWindow(AppSettings& settings, QWidget* parent = nullptr);
        ~MainWindow() override;

        void startGame(const QString& path);

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override;
        void changeEvent(QEvent* event) override;
        void closeEvent(QCloseEvent* event) override;
        void dragEnterEvent(QDragEnterEvent* event) override;
        void dropEvent(QDropEvent* event) override;

    private:
        // Montagem da janela
        void createActions();
        void createMenus();
        void createToolBar();
        void createStatusBar();
        void connectEmulation();

        // Configurações
        void applySettings();
        void applyTheme(AppSettings::Theme theme);
        void updateWindowIcon();
        void openSettings(SettingsWindow::Page page);

        // Lista de jogos
        void refreshGameList(bool full);
        void addGameDirectory();
        void openFile();
        void showGameContextMenu(const QString& path, const QPoint& position);
        void setCoverImage(const QString& path);
        void removeCoverImage(const QString& path);
        void showGameProperties();

        // Jogo em execução
        void togglePause();
        void stopGame();
        void toggleFullscreen();
        void takeScreenshot();
        bool handleKey(QKeyEvent* event, bool pressed);
        void triggerHotkey(AppSettings::Hotkey hotkey, bool pressed);
        void updateControllers();

        // Sinais da EmuThread
        void onGameStarted(const QString& path);
        void onGameStopped();
        void onStartFailed(const QString& path, const QString& error);
        void onPausedChanged(bool paused);
        void onPerformance(double fps, double speedPercent);
        void onGamepadChanged(int port, const QString& name, bool connected);
        void onGamepadHotkey(int hotkey, bool pressed);

        void updateActions();
        void updateStatus();

        AppSettings&    settings;
        GameList        gameList;
        EmuThread*      emu;
        QStackedWidget* central;
        GameListWidget* games;
        DisplayWidget*  display;
        QToolBar*       toolBar;
        QLineEdit*      search;
        QLabel*         statusLeft;
        QLabel*         statusRight;

        QAction* startFileAction;
        QAction* pauseAction;
        QAction* resetAction;
        QAction* closeGameAction;
        QAction* fullscreenAction;
        QAction* screenshotAction;
        QAction* settingsAction;
        QAction* exitAction;
        QAction* propertiesAction;
        QAction* addDirectoryAction;
        QAction* scanNewAction;
        QAction* rescanAllAction;
        QAction* listViewAction;
        QAction* gridViewAction;
        QAction* showTitlesAction;
        QAction* showListCoversAction;
        QMap<SettingsWindow::Page, QAction*> pageActions;

        GameEntry currentGame;
        bool      running = false;
        bool      paused = false;
        bool      autoPaused = false;
        QSet<int> heldKeys;
        QList<AppSettings::GameDirectory> scannedDirectories;

        QString  systemStyle;
        QPalette systemPalette;
};
