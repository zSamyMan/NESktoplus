#pragma once
#include <QApplication>
#include <QIcon>
#include <QPalette>
#include <QStandardPaths>
#include <initializer_list>

// Primeiro ícone disponível no tema do sistema (nomes freedesktop/Breeze)
inline QIcon themedIcon(std::initializer_list<const char*> names)
{
    for (const char* name : names)
        if (QIcon::hasThemeIcon(name)) return QIcon::fromTheme(name);
    return QIcon();
}

// Garante as pastas de ícones do sistema e um tema, mesmo fora do KDE/GNOME
inline void setupIconTheme()
{
    QStringList paths = QIcon::themeSearchPaths();
    for (const QString& dir : QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, "icons",
                                                        QStandardPaths::LocateDirectory))
        if (!paths.contains(dir)) paths.append(dir);
    QIcon::setThemeSearchPaths(paths);

    const bool dark = QApplication::palette().color(QPalette::Window).lightness() < 128;
    if (QIcon::themeName().isEmpty() || QIcon::themeName() == "hicolor")
        QIcon::setThemeName(dark ? "breeze-dark" : "breeze");
    QIcon::setFallbackThemeName("breeze");
}
