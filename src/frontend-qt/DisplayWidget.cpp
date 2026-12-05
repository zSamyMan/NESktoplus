#include "frontend-qt/DisplayWidget.h"

#include <QPainter>
#include <algorithm>
#include <QPainterPath>
#include <cmath>

namespace
{
    constexpr int OVERSCAN_LINES = 8;   // Linhas escondidas em cima e embaixo pelas TVs da época
}

DisplayWidget::DisplayWidget(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(256, 224);
    clock.start();

    messageTimer.setInterval(100);
    connect(&messageTimer, &QTimer::timeout, this, [this]
    {
        const qint64 now = clock.elapsed();
        messages.erase(std::remove_if(messages.begin(), messages.end(),
                                      [now](const Message& m) { return m.expiresAt <= now; }),
                       messages.end());
        if (messages.isEmpty()) messageTimer.stop();
        update();
    });
}

void DisplayWidget::setOptions(const Options& options)
{
    opts = options;
    update();
}

void DisplayWidget::setFrame(const QImage& frame)
{
    current = frame;
    update();
}

void DisplayWidget::clearFrame()
{
    current = QImage();
    messages.clear();
    fps = speed = 0.0;
    paused = false;
    update();
}

void DisplayWidget::showMessage(const QString& text, int milliseconds)
{
    if (!opts.showMessages) return;
    messages.append({ text, clock.elapsed() + milliseconds });
    messageTimer.start();
    update();
}

void DisplayWidget::setPerformance(double framesPerSecond, double speedPercent)
{
    fps = framesPerSecond;
    speed = speedPercent;
    if (opts.showFps || opts.showSpeed) update();
}

void DisplayWidget::setPaused(bool value)
{
    paused = value;
    update();
}

QRect DisplayWidget::sourceRect() const
{
    if (current.isNull()) return {};
    return opts.cropOverscan ? QRect(0, OVERSCAN_LINES, current.width(), current.height() - 2 * OVERSCAN_LINES)
                             : current.rect();
}

// Tamanho na escala 1 conforme a proporção, depois ampliado até caber na janela
QRect DisplayWidget::targetRect() const
{
    const QRect source = sourceRect();
    if (source.isEmpty()) return {};
    if (opts.aspect == AppSettings::AspectRatio::Stretch) return rect();

    double baseWidth = source.width();
    const double baseHeight = source.height();
    switch (opts.aspect)
    {
        case AppSettings::AspectRatio::Ratio4x3:       baseWidth = baseHeight * 4.0 / 3.0; break;
        case AppSettings::AspectRatio::PixelAspect8x7: baseWidth = source.width() * 8.0 / 7.0; break;
        default: break;
    }

    double scale = std::min(width() / baseWidth, height() / baseHeight);
    if (opts.integerScaling && scale >= 1.0)
        scale = std::floor(scale);

    const int w = int(baseWidth * scale), h = int(baseHeight * scale);
    return QRect((width() - w) / 2, (height() - h) / 2, w, h);
}

void DisplayWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);

    if (!current.isNull())
    {
        painter.setRenderHint(QPainter::SmoothPixmapTransform, opts.smoothFiltering);
        painter.drawImage(targetRect(), current, sourceRect());
    }
    drawOsd(painter);
}

void DisplayWidget::drawOsd(QPainter& painter)
{
    QFont font = painter.font();
    font.setPointSizeF(std::max(10.0, height() / 40.0));
    font.setBold(true);
    painter.setFont(font);
    const int line = painter.fontMetrics().height();

    QStringList stats;
    if (opts.showFps)   stats << QString("FPS: %1").arg(fps, 0, 'f', 1);
    if (opts.showSpeed) stats << QString("Velocidade: %1%").arg(int(std::round(speed)));
    for (int i = 0; i < stats.size(); i++)
        drawText(painter, QPoint(10, 10 + line * (i + 1)), stats[i]);

    if (paused && opts.showMessages)
    {
        const QString text = "Pausado";
        drawText(painter, QPoint(width() - painter.fontMetrics().horizontalAdvance(text) - 10, 10 + line), text);
    }

    for (int i = 0; i < messages.size(); i++)
        drawText(painter, QPoint(10, height() - 10 - line * (messages.size() - 1 - i)), messages[i].text);
}

// Texto com contorno, legível sobre qualquer imagem
void DisplayWidget::drawText(QPainter& painter, const QPoint& position, const QString& text)
{
    QPainterPath path;
    path.addText(position, painter.font(), text);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.strokePath(path, QPen(QColor(0, 0, 0, 200), 3));
    painter.fillPath(path, Qt::white);
}
