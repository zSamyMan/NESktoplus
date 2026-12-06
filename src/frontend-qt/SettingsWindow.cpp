#include "frontend-qt/SettingsWindow.h"
#include "frontend-qt/Icons.h"
#include "frontend-qt/SettingsPages.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

SettingsWindow::SettingsWindow(AppSettings& appSettings, const EmuThread* emu, QWidget* parent)
    : QDialog(parent)
    , settings(appSettings)
    , categories(new QListWidget)
    , stack(new QStackedWidget)
{
    setWindowTitle("Configurações");
    setWindowIcon(themedIcon({ "configure", "preferences-system" }));
    resize(780, 520);

    // Mesma ordem do enum Page
    pages = { new InterfaceSettingsPage, new GameListSettingsPage, new EmulationSettingsPage, new GraphicsSettingsPage,
              new OsdSettingsPage, new AudioSettingsPage, new ControllerSettingsPage(emu), new HotkeySettingsPage(emu) };

    categories->setIconSize(QSize(24, 24));
    categories->setFixedWidth(190);
    for (SettingsPage* page : pages)
    {
        categories->addItem(new QListWidgetItem(page->icon(), page->title()));
        page->load(settings.values());
        stack->addWidget(page);
    }
    connect(categories, &QListWidget::currentRowChanged, stack, &QStackedWidget::setCurrentIndex);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel |
                                         QDialogButtonBox::Apply | QDialogButtonBox::RestoreDefaults);
    buttons->button(QDialogButtonBox::Ok)->setText("OK");
    buttons->button(QDialogButtonBox::Cancel)->setText("Cancelar");
    buttons->button(QDialogButtonBox::Apply)->setText("Aplicar");
    buttons->button(QDialogButtonBox::RestoreDefaults)->setText("Restaurar Padrões");
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { apply(); accept(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, &SettingsWindow::apply);
    connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, &SettingsWindow::restoreDefaults);

    auto* content = new QHBoxLayout;
    content->addWidget(categories);
    content->addWidget(stack, 1);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(content);
    layout->addWidget(buttons);

    showPage(Page::Interface);
}

QIcon SettingsWindow::pageIcon(Page page)
{
    switch (page)
    {
        case Page::Interface:   return themedIcon({ "configure-toolbars", "preferences-desktop-theme", "preferences-desktop" });
        case Page::GameList:    return themedIcon({ "document-open-folder", "folder-open", "folder" });
        case Page::Emulation:   return themedIcon({ "chronometer", "games-config-options", "preferences-system" });
        case Page::Graphics:    return themedIcon({ "insert-image", "image-x-generic", "preferences-desktop-display" });
        case Page::Osd:         return themedIcon({ "view-statistics", "utilities-system-monitor", "dialog-information" });
        case Page::Audio:       return themedIcon({ "audio-volume-high", "audio-card" });
        case Page::Controllers: return themedIcon({ "input-gamepad", "input-gaming", "applications-games" });
        case Page::Hotkeys:     return themedIcon({ "input-keyboard", "preferences-desktop-keyboard-shortcuts" });
    }
    return {};
}

void SettingsWindow::showPage(Page page)
{
    categories->setCurrentRow(int(page));
}

void SettingsWindow::apply()
{
    AppSettings::Values values = settings.values();
    for (const SettingsPage* page : pages)
        page->save(values);
    settings.setValues(values);
}

// Restaura só a página visível; os diretórios de jogos são preservados
void SettingsWindow::restoreDefaults()
{
    AppSettings::Values values = AppSettings::defaults();
    values.gameList.directories = settings.values().gameList.directories;
    pages[stack->currentIndex()]->load(values);
}
