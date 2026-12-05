#pragma once
#include <QDialog>

#include "frontend-common/GameList.h"

// Propriedades de um jogo (somente leitura), a partir do cabeçalho iNES
class GamePropertiesDialog : public QDialog
{
    Q_OBJECT

    public:
        GamePropertiesDialog(const GameEntry& game, const QString& coverFile, QWidget* parent = nullptr);
};
