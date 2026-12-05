#pragma once
#include <QIcon>
#include <QPalette>
#include <QStandardPaths>
#include <initializer_list>

// Primeiro ícone disponível no tema atual ou no fallback embutido
inline QIcon themedIcon(std::initializer_list<const char*> names)
{
    for (const char* name : names)
        if (QIcon::hasThemeIcon(name)) return QIcon::fromTheme(name);
    return QIcon();
}

// Tema de ícones conforme o sistema e a paleta em uso:
//   Breeze do sistema -> breeze / breeze-dark
//   sem tema (ex.: Windows) -> subconjunto Breeze embutido (:/icons/nesktop-*)
//   outro tema (ex.: Adwaita) -> mantido; o embutido cobre os ícones que faltarem
namespace IconTheme
{
    inline QString& systemTheme()
    {
        static QString name;
        return name;
    }

    // Chamado uma vez, antes de qualquer ícone ser criado
    inline void initialize()
    {
        systemTheme() = QIcon::themeName();

        QStringList paths = QIcon::themeSearchPaths();
        for (const QString& dir : QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, "icons",
                                                            QStandardPaths::LocateDirectory))
            if (!paths.contains(dir)) paths.append(dir);
        QIcon::setThemeSearchPaths(paths);
    }

    inline void update(const QPalette& palette)
    {
        const bool    dark     = palette.color(QPalette::Window).lightness() < 128;
        const QString embedded = dark ? "nesktop-dark" : "nesktop-light";
        const QString system   = systemTheme();

        if (system.startsWith("breeze") && QIcon::hasThemeIcon("document-open"))
            QIcon::setThemeName(dark ? "breeze-dark" : "breeze");
        else if (system.isEmpty() || system == "hicolor")
            QIcon::setThemeName(embedded);
        else
            QIcon::setThemeName(system);

        QIcon::setFallbackThemeName(embedded);
    }
}
