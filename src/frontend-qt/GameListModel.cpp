#include "frontend-qt/GameListModel.h"

#include <QDir>
#include <QFileInfo>
#include <QLinearGradient>
#include <QPainter>

namespace
{
    const QStringList COVER_EXTENSIONS = { "png", "jpg", "jpeg", "webp", "bmp" };
}

GameListModel::GameListModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

void GameListModel::setGames(const std::vector<GameEntry>& list)
{
    beginResetModel();
    games = list;
    coverCache.clear();
    endResetModel();
}

const GameEntry* GameListModel::entry(const QModelIndex& index) const
{
    if (!index.isValid() || index.row() >= int(games.size())) return nullptr;
    return &games[index.row()];
}

const GameEntry* GameListModel::entry(const QString& path) const
{
    for (const GameEntry& game : games)
        if (QString::fromStdString(game.path) == path) return &game;
    return nullptr;
}

void GameListModel::setCoversDirectory(const QString& directory)
{
    if (directory == coversDirectory) return;
    beginResetModel();
    coversDirectory = directory;
    coverCache.clear();
    endResetModel();
}

void GameListModel::setShowListCovers(bool show)
{
    if (show == showListCovers) return;
    beginResetModel();
    showListCovers = show;
    endResetModel();
}

void GameListModel::refreshCover(const QString& path)
{
    coverCache.remove(path);
    for (int row = 0; row < int(games.size()); row++)
        if (QString::fromStdString(games[row].path) == path)
            emit dataChanged(index(row, 0), index(row, ColumnCount - 1));
}

// Procura "<título>.<ext>" e depois "<nome do arquivo>.<ext>" na pasta de capas
QString GameListModel::findCoverFile(const GameEntry& game) const
{
    if (coversDirectory.isEmpty()) return {};
    const QDir dir(coversDirectory);
    const QStringList names = { coverBaseName(QString::fromStdString(game.title)),
                                QFileInfo(QString::fromStdString(game.fileName)).completeBaseName() };
    for (const QString& name : names)
        for (const QString& ext : COVER_EXTENSIONS)
        {
            const QString file = dir.filePath(name + "." + ext);
            if (QFileInfo::exists(file)) return file;
        }
    return {};
}

QString GameListModel::coverBaseName(const QString& title)
{
    QString name = title;
    for (QChar invalid : QString("/\\:*?\"<>|"))
        name.replace(invalid, '_');
    return name;
}

QString GameListModel::compatibilityText(const GameEntry& game)
{
    switch (game.status)
    {
        case CartridgePort::Status::Ok:                return "Compatível";
        case CartridgePort::Status::UnsupportedMapper: return QString("Mapper %1 não suportado").arg(game.mapperId);
        case CartridgePort::Status::Corrupted:         return "Arquivo corrompido";
        default:                                       return "Arquivo inválido";
    }
}

QString GameListModel::sizeText(uint64_t bytes)
{
    if (bytes >= 1024 * 1024) return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QString("%1 KB").arg(bytes / 1024);
}

int GameListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(games.size());
}

int GameListModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant GameListModel::data(const QModelIndex& index, int role) const
{
    const GameEntry* game = entry(index);
    if (!game) return {};

    switch (role)
    {
        case PathRole:     return QString::fromStdString(game->path);
        case PlayableRole: return game->isPlayable();
        case CoverRole:    return cover(*game);
        case Qt::ToolTipRole:
            return QString("%1\n%2").arg(QString::fromStdString(game->fileName), compatibilityText(*game));
        case Qt::ForegroundRole:
            if (!game->isPlayable() && index.column() != Title) return QColor(Qt::gray);
            return {};
        case Qt::DecorationRole:
            if (index.column() == Title && showListCovers)
                return cover(*game).scaled(QSize(32, 45), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            return {};
        case Qt::DisplayRole:
            switch (index.column())
            {
                case Title:         return QString::fromStdString(game->title);
                case FileName:      return QString::fromStdString(game->fileName);
                case Mapper:        return game->status == CartridgePort::Status::NotNesFile ? QVariant() : QVariant(game->mapperId);
                case PrgSize:       return game->prgSize ? sizeText(game->prgSize) : QString();
                case ChrSize:       return game->usesChrRam ? QString("RAM") : (game->chrSize ? sizeText(game->chrSize) : QString());
                case FileSize:      return sizeText(game->fileSize);
                case Compatibility: return compatibilityText(*game);
            }
            return {};
        default:
            return {};
    }
}

QVariant GameListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
    static const char* headers[ColumnCount] = { "Título", "Arquivo", "Mapper", "PRG ROM", "CHR", "Tamanho", "Compatibilidade" };
    return QString(headers[section]);
}

QPixmap GameListModel::cover(const GameEntry& game) const
{
    const QString key = QString::fromStdString(game.path);
    auto cached = coverCache.find(key);
    if (cached != coverCache.end()) return cached.value();

    QPixmap result;
    const QString file = findCoverFile(game);
    if (!file.isEmpty() && result.load(file))
        result = result.scaled(coverSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    else
        result = placeholder(game);

    coverCache.insert(key, result);
    return result;
}

// Capa genérica: cartão escuro com o título
QPixmap GameListModel::placeholder(const GameEntry& game) const
{
    const QSize size = coverSize();
    QPixmap pixmap(size);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);

    QLinearGradient gradient(0, 0, 0, size.height());
    gradient.setColorAt(0.0, QColor(58, 58, 66));
    gradient.setColorAt(1.0, QColor(28, 28, 32));
    p.setPen(QPen(QColor(90, 90, 100), 1));
    p.setBrush(gradient);
    p.drawRoundedRect(QRectF(0.5, 0.5, size.width() - 1, size.height() - 1), 6, 6);

    // Silhueta de cartucho
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 28));
    p.drawRoundedRect(QRectF(size.width() * 0.2, size.height() * 0.12, size.width() * 0.6, size.height() * 0.42), 4, 4);
    p.setBrush(QColor(255, 255, 255, 18));
    p.drawRect(QRectF(size.width() * 0.3, size.height() * 0.18, size.width() * 0.4, size.height() * 0.2));

    QFont font = p.font();
    font.setBold(true);
    font.setPointSize(11);
    p.setFont(font);
    p.setPen(QColor(230, 230, 235));
    p.drawText(QRect(10, int(size.height() * 0.6), size.width() - 20, int(size.height() * 0.35)),
               Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, QString::fromStdString(game.title));
    return pixmap;
}
