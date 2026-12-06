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
#include "frontend-common/GamepadBindings.h"

class AudioOutput;
class GamepadInput;
class NesSystem;

// Thread de emulação: dona da NesSystem, da saída de áudio e dos gamepads.
// A interface só envia comandos (fila) e teclas (atômicos); recebe quadros por sinal.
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
            std::array<GamepadBindings, 2> gamepadBindings{ GamepadBindings::defaults(), GamepadBindings::defaults() };
            std::vector<GamepadControl>    gamepadHotkeys;     // Índice = AppSettings::Hotkey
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
        void setButtons(int port, uint8_t state);     // Botões vindos do teclado

        // Estado cru dos gamepads (seguro em qualquer thread): usado pela captura nas configurações
        GamepadState gamepadState(int port) const;
        QString      gamepadName(int port) const;      // Vazio se não houver gamepad na porta

    signals:
        void gameStarted(const QString& path);
        void gameStopped();
        void startFailed(const QString& path, const QString& error);
        void frameReady(const QImage& frame);
        void pausedChanged(bool paused);
        void performanceUpdated(double fps, double speedPercent);
        void gamepadChanged(int port, const QString& name, bool connected);
        void gamepadHotkey(int hotkey, bool pressed);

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
        void updateInput();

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
        std::array<std::atomic<uint8_t>, 2>                keyboardButtons{};
        std::array<std::atomic<GamepadState>, 2>           padStates{};
        mutable std::mutex                                 padNamesMutex;
        std::array<QString, 2>                             padNames;
        std::array<std::shared_ptr<StandardController>, 2> controllers;

        // Estado da thread de emulação
        std::unique_ptr<NesSystem>   system;
        std::unique_ptr<AudioOutput> audio;
        std::unique_ptr<GamepadInput> gamepads;
        std::vector<bool>             hotkeyHeld;      // Estado anterior de cada atalho do gamepad
        std::vector<int16_t>         samples;
        Config      config;
        bool        paused = false;
        NesPalette  palette;
        std::array<QRgb, 512> colours{};

        Clock::time_point lastInputPoll;
        Clock::time_point nextFrame;
        Clock::time_point lastPublish;
        Clock::time_point perfStart;
        int               perfFrames = 0;
};
