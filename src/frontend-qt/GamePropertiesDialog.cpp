#include "frontend-qt/GamePropertiesDialog.h"
#include "frontend-qt/GameListModel.h"
#include "frontend-qt/Icons.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
    QString formatName(CartridgePort::FileFormat format)
    {
        switch (format)
        {
            case CartridgePort::FileFormat::ArchaicINES: return "iNES (antigo)";
            case CartridgePort::FileFormat::INES:        return "iNES 1.0";
            case CartridgePort::FileFormat::NES20:       return "NES 2.0";
        }
        return {};
    }

    QLabel* value(const QString& text)
    {
        auto* label = new QLabel(text);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        label->setWordWrap(true);
        return label;
    }
}

GamePropertiesDialog::GamePropertiesDialog(const GameEntry& game, const QString& coverFile, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Propriedades do Jogo - " + QString::fromStdString(game.title));
    setWindowIcon(themedIcon({ "document-properties" }));
    setMinimumWidth(480);

    const bool header = game.status != CartridgePort::Status::NotNesFile &&
                        game.status != CartridgePort::Status::FileNotFound;

    auto* form = new QFormLayout;
    form->addRow("Título:",  value(QString::fromStdString(game.title)));
    form->addRow("Arquivo:", value(QString::fromStdString(game.fileName)));
    form->addRow("Caminho:", value(QString::fromStdString(game.path)));
    form->addRow("Tamanho:", value(GameListModel::sizeText(game.fileSize)));
    if (header)
    {
        form->addRow("Formato:",       value(formatName(game.format)));
        form->addRow("Mapper:",        value(QString::number(game.mapperId)));
        form->addRow("PRG ROM:",       value(GameListModel::sizeText(game.prgSize)));
        form->addRow("CHR:",           value(game.usesChrRam ? "8 KB de CHR RAM" : GameListModel::sizeText(game.chrSize) + " de CHR ROM"));
        form->addRow("Espelhamento:",  value(game.mirroring == CartridgePort::Mirroring::Vertical ? "Vertical" : "Horizontal"));
    }
    form->addRow("Compatibilidade:", value(GameListModel::compatibilityText(game)));
    form->addRow("Capa:", value(coverFile.isEmpty() ? "Nenhuma (capa gerada)" : coverFile));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    buttons->button(QDialogButtonBox::Close)->setText("Fechar");
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}
