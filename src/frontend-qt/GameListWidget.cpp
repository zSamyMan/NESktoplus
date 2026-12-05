#include "frontend-qt/GameListWidget.h"
#include "frontend-qt/GameGridDelegate.h"
#include "frontend-qt/GameListModel.h"

#include <QHeaderView>
#include <QLabel>
#include <QListView>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QTableView>
#include <QVBoxLayout>

GameListWidget::GameListWidget(QWidget* parent)
    : QWidget(parent)
    , model(new GameListModel(this))
    , proxy(new QSortFilterProxyModel(this))
    , gridDelegate(new GameGridDelegate(this))
    , pages(new QStackedWidget(this))
    , list(new QTableView(this))
    , grid(new QListView(this))
    , emptyLabel(new QLabel(this))
{
    proxy->setSourceModel(model);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
    proxy->setFilterKeyColumn(GameListModel::Title);

    list->setModel(proxy);
    list->setSelectionBehavior(QAbstractItemView::SelectRows);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    list->setSortingEnabled(true);
    list->sortByColumn(GameListModel::Title, Qt::AscendingOrder);
    list->setShowGrid(false);
    list->setAlternatingRowColors(true);
    list->setContextMenuPolicy(Qt::CustomContextMenu);
    list->verticalHeader()->hide();
    list->horizontalHeader()->setHighlightSections(false);
    list->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    list->horizontalHeader()->setSectionResizeMode(GameListModel::Title, QHeaderView::Stretch);

    grid->setModel(proxy);
    grid->setModelColumn(GameListModel::Title);
    grid->setItemDelegate(gridDelegate);
    grid->setViewMode(QListView::IconMode);
    grid->setResizeMode(QListView::Adjust);
    grid->setMovement(QListView::Static);
    grid->setUniformItemSizes(true);
    grid->setSpacing(6);
    grid->setFrameShape(QFrame::NoFrame);
    grid->setMouseTracking(true);
    grid->setSelectionMode(QAbstractItemView::SingleSelection);
    grid->setContextMenuPolicy(Qt::CustomContextMenu);
    grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setWordWrap(true);
    emptyLabel->setText("Nenhum jogo encontrado.\n\nUse Configurações > Adicionar Diretório dos Jogos... "
                        "ou Sistema > Iniciar Arquivo...");

    pages->addWidget(list);
    pages->addWidget(grid);
    pages->addWidget(emptyLabel);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(pages);

    for (QAbstractItemView* itemView : { static_cast<QAbstractItemView*>(list), static_cast<QAbstractItemView*>(grid) })
    {
        connect(itemView, &QAbstractItemView::activated, this, [this](const QModelIndex& index)
        {
            emit gameActivated(pathAt(index));
        });
        connect(itemView, &QWidget::customContextMenuRequested, this, [this, itemView](const QPoint& pos)
        {
            const QModelIndex index = itemView->indexAt(pos);
            if (index.isValid())
                emit contextMenuRequested(pathAt(index), itemView->viewport()->mapToGlobal(pos));
        });
        connect(itemView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &GameListWidget::selectionChanged);
    }
    updatePage();
}

void GameListWidget::setGames(const std::vector<GameEntry>& games)
{
    model->setGames(games);
    updatePage();
}

void GameListWidget::setView(AppSettings::GameListView value)
{
    view = value;
    updatePage();
}

void GameListWidget::setShowTitles(bool show)
{
    gridDelegate->setShowTitles(show);
    grid->doItemsLayout();          // O tamanho dos itens muda com o título
    grid->viewport()->update();
}

void GameListWidget::setShowListCovers(bool show)
{
    model->setShowListCovers(show);
    list->setIconSize(QSize(32, 45));
}

void GameListWidget::setCoversDirectory(const QString& directory) { model->setCoversDirectory(directory); }
void GameListWidget::refreshCover(const QString& path)             { model->refreshCover(path); }
QString GameListWidget::coverFile(const GameEntry& game) const     { return model->findCoverFile(game); }
const GameEntry* GameListWidget::game(const QString& path) const   { return model->entry(path); }

void GameListWidget::setFilter(const QString& text)
{
    proxy->setFilterFixedString(text);
}

const GameEntry* GameListWidget::selectedGame() const
{
    const QAbstractItemView* current = (view == AppSettings::GameListView::List)
        ? static_cast<const QAbstractItemView*>(list) : static_cast<const QAbstractItemView*>(grid);
    const QModelIndexList selected = current->selectionModel()->selectedIndexes();
    return selected.isEmpty() ? nullptr : model->entry(proxy->mapToSource(selected.first()));
}

QString GameListWidget::pathAt(const QModelIndex& proxyIndex) const
{
    return proxyIndex.data(GameListModel::PathRole).toString();
}

void GameListWidget::updatePage()
{
    if (model->rowCount() == 0) pages->setCurrentWidget(emptyLabel);
    else pages->setCurrentWidget(view == AppSettings::GameListView::List ? static_cast<QWidget*>(list) : grid);
}
