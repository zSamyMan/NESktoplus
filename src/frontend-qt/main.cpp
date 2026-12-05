// Nesktop: frontend Qt (inspirado na organização do duckstation-qt)
#include <QApplication>
#include <QPalette>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include "frontend-common/Version.h"
#include "frontend-qt/AppSettings.h"
#include "frontend-qt/Icons.h"
#include "frontend-qt/MainWindow.h"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(NESKTOP_NAME);
    QApplication::setApplicationVersion(NESKTOP_VERSION);
    QApplication::setDesktopFileName("nesktop");
    IconTheme::initialize();
    IconTheme::update(QApplication::palette());

    // Textos do próprio Qt (botões padrão, nomes de teclas) em português, se instalados
    QTranslator qtTranslator;
    if (qtTranslator.load(QLocale(QLocale::Portuguese, QLocale::Brazil), "qtbase", "_",
                          QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QApplication::installTranslator(&qtTranslator);

    AppSettings settings;
    MainWindow window(settings);
    window.show();

    // Uso opcional: nesktop-qt jogo.nes
    const QStringList args = QApplication::arguments();
    if (args.size() > 1)
        window.startGame(args.at(1));

    return app.exec();
}
