#pragma once
#include <QAbstractTableModel>
#include <QHash>
#include <QPixmap>
#include <vector>

#include "frontend-common/GameList.h"

// Modelo da lista de jogos, compartilhado pelas vistas de lista e de grade
class GameListModel : public QAbstractTableModel
{
    Q_OBJECT

    public:
        enum Column { Title, FileName, Mapper, PrgSize, ChrSize, FileSize, Compatibility, ColumnCount };
        enum Role   { PathRole = Qt::UserRole, PlayableRole, CoverRole };

        explicit GameListModel(QObject* parent = nullptr);

        void setGames(const std::vector<GameEntry>& games);
        const GameEntry* entry(const QModelIndex& index) const;
        const GameEntry* entry(const QString& path) const;

        void setCoversDirectory(const QString& directory);
        void setShowListCovers(bool show);
        void refreshCover(const QString& path);

        QString findCoverFile(const GameEntry& game) const;
        static QString coverBaseName(const QString& title);    // Título sem caracteres inválidos em arquivos
        static QSize   coverSize() { return QSize(160, 224); }
        static QString compatibilityText(const GameEntry& game);
        static QString sizeText(uint64_t bytes);

        int      rowCount(const QModelIndex& parent = {}) const override;
        int      columnCount(const QModelIndex& parent = {}) const override;
        QVariant data(const QModelIndex& index, int role) const override;
        QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    private:
        QPixmap cover(const GameEntry& game) const;
        QPixmap placeholder(const GameEntry& game) const;

        std::vector<GameEntry> games;
        QString coversDirectory;
        bool    showListCovers = false;
        mutable QHash<QString, QPixmap> coverCache;
};
