#include "frontend-qt/GameGridDelegate.h"
#include "frontend-qt/GameListModel.h"

#include <QApplication>
#include <QPainter>

void GameGridDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered  = option.state & QStyle::State_MouseOver;
    if (selected || hovered)
    {
        QColor highlight = option.palette.color(QPalette::Highlight);
        highlight.setAlpha(selected ? 110 : 45);
        painter->setPen(Qt::NoPen);
        painter->setBrush(highlight);
        painter->drawRoundedRect(QRectF(option.rect).adjusted(2, 2, -2, -2), 6, 6);
    }

    const bool playable = index.data(GameListModel::PlayableRole).toBool();
    const QPixmap cover = index.data(GameListModel::CoverRole).value<QPixmap>();
    const QSize area = GameListModel::coverSize();
    const QPoint origin(option.rect.x() + (option.rect.width() - cover.width()) / 2,
                        option.rect.y() + PADDING + (area.height() - cover.height()));
    painter->setOpacity(playable ? 1.0 : 0.45);         // Mapper não suportado: esmaecido
    painter->drawPixmap(origin, cover);
    painter->setOpacity(1.0);

    if (showTitles)
    {
        const QRect titleRect(option.rect.x() + 4, option.rect.y() + PADDING + area.height() + 6,
                              option.rect.width() - 8, TITLE_HEIGHT);
        painter->setPen(option.palette.color(playable ? QPalette::Text : QPalette::PlaceholderText));
        const QString title = painter->fontMetrics().elidedText(index.data(Qt::DisplayRole).toString(),
                                                                Qt::ElideRight, titleRect.width() * 2 - 20);
        painter->drawText(titleRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, title);
    }
    painter->restore();
}

QSize GameGridDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const
{
    const QSize cover = GameListModel::coverSize();
    return QSize(cover.width() + 2 * PADDING, cover.height() + 2 * PADDING + (showTitles ? TITLE_HEIGHT + 6 : 0));
}
