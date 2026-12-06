#pragma once
#include <QDialog>
#include <vector>

#include "frontend-qt/AppSettings.h"

class EmuThread;
class QListWidget;
class QStackedWidget;
class SettingsPage;

// Janela de configurações: categorias à esquerda, páginas à direita.
// As páginas são tratadas pelo contrato SettingsPage.
class SettingsWindow : public QDialog
{
    Q_OBJECT

    public:
        enum class Page { Interface, GameList, Emulation, Graphics, Osd, Audio, Controllers, Hotkeys };

        // "emu" fornece o estado dos gamepads às páginas de controles e atalhos
        SettingsWindow(AppSettings& settings, const EmuThread* emu, QWidget* parent = nullptr);

        void showPage(Page page);
        static QIcon pageIcon(Page page);

    private:
        void apply();
        void restoreDefaults();

        AppSettings&               settings;
        std::vector<SettingsPage*> pages;
        QListWidget*               categories;
        QStackedWidget*            stack;
};
