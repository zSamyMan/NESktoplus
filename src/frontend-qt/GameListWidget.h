#pragma once
#include <QWidget>
#include <vector>

#include "frontend-common/GameList.h"
#include "frontend-qt/AppSettings.h"

class QLabel;
class QListView;
class QModelIndex;
class QSortFilterProxyModel;
class QStackedWidget;
class QTableView;
class GameGridDelegate;
class GameListModel;

// Lista de jogos com vista em lista (tabela) ou grade (capas) e filtro de busca
class GameListWidget : public QWidget
{
    Q_OBJECT

    public:
        explicit GameListWidget(QWidget* parent = nullptr);

        void setGames(const std::vector<GameEntry>& games);
        void setView(AppSettings::GameListView view);
        void setShowTitles(bool show);
        void setShowListCovers(bool show);
        void setCoversDirectory(const QString& directory);
        void setFilter(const QString& text);
        void refreshCover(const QString& path);

        const GameEntry* selectedGame() const;
        const GameEntry* game(const QString& path) const;
        QString          coverFile(const GameEntry& game) const;

    signals:
        void gameActivated(const QString& path);
        void selectionChanged();
        void contextMenuRequested(const QString& path, const QPoint& globalPosition);

    private:
        QString pathAt(const QModelIndex& proxyIndex) const;
        void    updatePage();

        GameListModel*         model;
        QSortFilterProxyModel* proxy;
        GameGridDelegate*      gridDelegate;
        QStackedWidget*        pages;
        QTableView*            list;
        QListView*             grid;
        QLabel*                emptyLabel;
        AppSettings::GameListView view = AppSettings::GameListView::Grid;
};
