#pragma once
#include <QElapsedTimer>
#include <QImage>
#include <QList>
#include <QTimer>
#include <QWidget>

#include "frontend-qt/AppSettings.h"

// Área de exibição do jogo: escala o quadro e desenha o OSD (FPS, mensagens)
class DisplayWidget : public QWidget
{
    Q_OBJECT

    public:
        struct Options
        {
            AppSettings::AspectRatio aspect = AppSettings::AspectRatio::Ratio4x3;
            bool integerScaling = false;
            bool smoothFiltering = false;
            bool cropOverscan = false;
            bool showFps = false;
            bool showSpeed = false;
            bool showMessages = true;
        };

        explicit DisplayWidget(QWidget* parent = nullptr);

        void setOptions(const Options& options);
        void setFrame(const QImage& frame);
        void clearFrame();
        const QImage& frame() const { return current; }

        void showMessage(const QString& text, int milliseconds = 2500);
        void setPerformance(double fps, double speedPercent);
        void setPaused(bool paused);

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        struct Message
        {
            QString text;
            qint64  expiresAt;
        };

        QRect sourceRect() const;
        QRect targetRect() const;
        void  drawOsd(QPainter& painter);
        static void drawText(QPainter& painter, const QPoint& position, const QString& text);

        Options        opts;
        QImage         current;
        QList<Message> messages;
        QElapsedTimer  clock;
        QTimer         messageTimer;
        double         fps = 0.0;
        double         speed = 0.0;
        bool           paused = false;
};
