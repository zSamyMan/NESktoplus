#include "frontend-qt/EmuThread.h"

#include <algorithm>

#include "core/system/NesSystem.h"
#include "frontend-common/SdlAudioOutput.h"
#include "frontend-common/SdlGamepadInput.h"

namespace
{
    constexpr double   NES_FPS      = 60.0988;     // NTSC
    constexpr uint32_t SAMPLE_RATE  = 44100;
    constexpr size_t   AUDIO_TARGET = 2048;        // ~2 quadros de som na fila
    constexpr auto     INPUT_PERIOD = std::chrono::milliseconds(2);    // Leitura dos gamepads a até 500 Hz
}

EmuThread::EmuThread(QObject* parent)
    : QThread(parent)
{
    for (auto& controller : controllers)
        controller = std::make_shared<StandardController>();

    for (int colour = 0; colour < 512; colour++)
    {
        Rgb c = palette.rgb(NesColour(colour));
        colours[colour] = qRgb(c.r, c.g, c.b);
    }
}

EmuThread::~EmuThread()
{
    quitRequested = true;
    wake.notify_one();
    wait();
}

void EmuThread::startGame(const QString& path) { post([this, path] { openGame(path); }); }
void EmuThread::stopGame()                     { post([this] { closeGame(); }); }
void EmuThread::resetGame()                    { post([this] { if (system) system->reset(); }); }

void EmuThread::setPaused(bool value)
{
    post([this, value]
    {
        if (!system || paused == value) return;
        paused = value;
        if (audio) { audio->clear(); audio->setPaused(paused); }
        nextFrame = Clock::now();
        emit pausedChanged(paused);
    });
}

void EmuThread::applyConfig(const Config& value)
{
    post([this, value]
    {
        config = value;
        updateAudioDevice();
        if (system)
            system->connectInput(1, config.port2Enabled ? controllers[1] : nullptr);
    });
}

void EmuThread::setButtons(int port, uint8_t state)
{
    if (port >= 0 && port < int(keyboardButtons.size()))
        keyboardButtons[port] = state;
}

GamepadState EmuThread::gamepadState(int port) const
{
    return (port >= 0 && port < int(padStates.size())) ? padStates[port].load() : 0;
}

QString EmuThread::gamepadName(int port) const
{
    std::lock_guard<std::mutex> lock(padNamesMutex);
    return (port >= 0 && port < int(padNames.size())) ? padNames[port] : QString();
}

void EmuThread::post(std::function<void()> command)
{
    {
        std::lock_guard<std::mutex> lock(mutex);
        commands.push_back(std::move(command));
    }
    wake.notify_one();
}

void EmuThread::processCommands()
{
    std::deque<std::function<void()>> pending;
    {
        std::lock_guard<std::mutex> lock(mutex);
        pending.swap(commands);
    }
    for (auto& command : pending)
        command();
}

// Espera por um comando novo ou até o tempo acabar
void EmuThread::idle(Clock::duration timeout)
{
    std::unique_lock<std::mutex> lock(mutex);
    wake.wait_for(lock, timeout, [this] { return !commands.empty() || quitRequested; });
}

void EmuThread::run()
{
    // Os gamepads vivem nesta thread, que também usa o SDL para o áudio
    gamepads = std::make_unique<SdlGamepadInput>();
    if (!gamepads->open()) gamepads.reset();

    while (!quitRequested)
    {
        processCommands();
        updateInput();
        if (system && !paused)
            emulate();
        else
            idle(std::chrono::milliseconds(50));
    }
    closeGame();
    gamepads.reset();
}

// Única escrita nos controles: teclado (vindo da interface) + gamepad da mesma porta.
// Também detecta os atalhos configurados no gamepad (qualquer porta).
void EmuThread::updateInput()
{
    const auto now = Clock::now();
    if (now - lastInputPoll < INPUT_PERIOD) return;
    lastInputPoll = now;

    if (gamepads)
        for (const GamepadInput::Change& change : gamepads->poll())
        {
            const QString name = QString::fromStdString(change.name);
            {
                std::lock_guard<std::mutex> lock(padNamesMutex);
                padNames[change.slot] = change.connected ? name : QString();
            }
            emit gamepadChanged(change.slot, name, change.connected);
        }

    GamepadState any = 0;
    for (size_t port = 0; port < controllers.size(); port++)
    {
        const GamepadState state = gamepads ? gamepads->state(int(port)) : 0;
        padStates[port] = state;
        any |= state;
        controllers[port]->setButtons(keyboardButtons[port] | config.gamepadBindings[port].toNes(state));
    }

    hotkeyHeld.resize(config.gamepadHotkeys.size(), false);
    for (size_t h = 0; h < config.gamepadHotkeys.size(); h++)
    {
        const bool held = isPressed(any, config.gamepadHotkeys[h]);
        if (held != hotkeyHeld[h])
        {
            hotkeyHeld[h] = held;
            emit gamepadHotkey(int(h), held);
        }
    }
}

void EmuThread::openGame(const QString& path)
{
    closeGame();

    auto candidate = std::make_unique<NesSystem>();
    std::string error;
    if (!candidate->loadCartridge(path.toStdString(), &error))
    {
        emit startFailed(path, QString::fromStdString(error));
        return;
    }

    system = std::move(candidate);
    system->setAudioSampleRate(SAMPLE_RATE);
    system->connectInput(0, controllers[0]);
    system->connectInput(1, config.port2Enabled ? controllers[1] : nullptr);

    paused = false;
    updateAudioDevice();
    nextFrame = perfStart = lastPublish = Clock::now();
    perfFrames = 0;
    emit gameStarted(path);
}

void EmuThread::closeGame()
{
    if (!system) return;
    system.reset();
    audio.reset();
    paused = false;
    emit gameStopped();
}

void EmuThread::updateAudioDevice()
{
    if (!system || !config.audioEnabled) { audio.reset(); return; }
    if (audio) return;

    auto device = std::make_unique<SdlAudioOutput>();
    if (device->open(SAMPLE_RATE))
        audio = std::move(device);
}

// Ritmo: pela fila de áudio (velocidade normal), por relógio (sem áudio ou
// avanço rápido limitado) ou o mais rápido possível (sem limite)
void EmuThread::emulate()
{
    const bool fast       = fastForward;
    const int  multiplier = fast ? config.fastForwardSpeed : 1;
    const bool unlimited  = !config.limitSpeed || multiplier == 0;

    if (unlimited)
    {
        runFrame(false, true);
        return;
    }

    if (audio && !fast)
    {
        if (audio->queuedSamples() < AUDIO_TARGET) runFrame(true, false);
        else                                       idle(std::chrono::milliseconds(1));
        return;
    }

    const auto interval = std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<double>(1.0 / (NES_FPS * multiplier)));
    const auto now = Clock::now();
    if (now < nextFrame)
    {
        idle(std::min<Clock::duration>(nextFrame - now, std::chrono::milliseconds(2)));
        return;
    }

    nextFrame = (now - nextFrame > std::chrono::milliseconds(100)) ? now + interval : nextFrame + interval;
    runFrame(fast && !config.muteOnFastForward, fast);
}

void EmuThread::runFrame(bool keepAudio, bool throttle)
{
    system->runFrame();

    samples.clear();
    system->drainAudio(samples);
    if (audio)
    {
        if (keepAudio && audio->queuedSamples() < 4 * AUDIO_TARGET)
        {
            const int volume = config.volume;
            for (int16_t& s : samples) s = int16_t(s * volume / 100);
            audio->queue(samples.data(), samples.size());
        }
        else if (!keepAudio)
            audio->clear();
    }

    publishFrame(throttle);
    measurePerformance();
}

// No avanço rápido, envia no máximo ~60 quadros por segundo à interface
void EmuThread::publishFrame(bool throttle)
{
    const auto now = Clock::now();
    if (throttle && now - lastPublish < std::chrono::milliseconds(15))
        return;
    lastPublish = now;

    const FrameBuffer& frame = system->frame();
    QImage image(frame.width(), frame.height(), QImage::Format_RGB32);
    for (int y = 0; y < frame.height(); y++)
    {
        QRgb* line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < frame.width(); x++)
            line[x] = colours[frame.at(x, y) & 0x1FF];
    }
    emit frameReady(image);
}

void EmuThread::measurePerformance()
{
    perfFrames++;
    const double elapsed = std::chrono::duration<double>(Clock::now() - perfStart).count();
    if (elapsed < 1.0) return;

    const double fps = perfFrames / elapsed;
    emit performanceUpdated(fps, fps / NES_FPS * 100.0);
    perfFrames = 0;
    perfStart  = Clock::now();
}
