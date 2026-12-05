#pragma once
#include <QImage>
#include <QString>
#include <QThread>

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "core/input/StandardController.h"
#include "core/ppu/NesPalette.h"

class AudioOutput;
class NesSystem;

// Thread de emulação: dona da NesSystem e da saída de áudio.
// A interface só envia comandos (fila) e botões (atômicos); recebe quadros por sinal.
class EmuThread : public QThread
{
    Q_OBJECT

    public:
        struct Config
        {
            bool limitSpeed = true;
            int  fastForwardSpeed = 3;      // 0 = sem limite
            bool audioEnabled = true;
            int  volume = 100;
            bool muteOnFastForward = true;
            bool port2Enabled = false;
        };

        explicit EmuThread(QObject* parent = nullptr);
        ~EmuThread() override;

        // Chamados pela thread da interface
        void startGame(const QString& path);
        void stopGame();
        void resetGame();
        void setPaused(bool paused);
        void setFastForward(bool enabled) { fastForward = enabled; wake.notify_one(); }
        void applyConfig(const Config& config);
        void setButtons(int port, uint8_t state);

    signals:
        void gameStarted(const QString& path);
        void gameStopped();
        void startFailed(const QString& path, const QString& error);
        void frameReady(const QImage& frame);
        void pausedChanged(bool paused);
        void performanceUpdated(double fps, double speedPercent);

    protected:
        void run() override;

    private:
        using Clock = std::chrono::steady_clock;

        void post(std::function<void()> command);
        void processCommands();
        void idle(Clock::duration timeout);

        void openGame(const QString& path);
        void closeGame();
        void updateAudioDevice();

        void emulate();
        void runFrame(bool keepAudio, bool throttle);
        void publishFrame(bool throttle);
        void measurePerformance();

        // Estado compartilhado entre as threads
        std::mutex                         mutex;
        std::condition_variable            wake;
        std::deque<std::function<void()>>  commands;
        std::atomic<bool>                  quitRequested{false};
        std::atomic<bool>                  fastForward{false};
        std::array<std::shared_ptr<StandardController>, 2> controllers;

        // Estado da thread de emulação
        std::unique_ptr<NesSystem>   system;
        std::unique_ptr<AudioOutput> audio;
        std::vector<int16_t>         samples;
        Config      config;
        bool        paused = false;
        NesPalette  palette;
        std::array<QRgb, 512> colours{};

        Clock::time_point nextFrame;
        Clock::time_point lastPublish;
        Clock::time_point perfStart;
        int               perfFrames = 0;
};
