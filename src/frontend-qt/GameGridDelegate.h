#pragma once
#include <QStyledItemDelegate>

// Desenha um jogo na grade
class GameGridDelegate : public QStyledItemDelegate
{
    Q_OBJECT

    public:
        using QStyledItemDelegate::QStyledItemDelegate;

        void setShowTitles(bool show) { showTitles = show; }

        void  paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    private:
        static constexpr int PADDING = 8;
        static constexpr int TITLE_HEIGHT = 36;

        bool showTitles = true;
};
