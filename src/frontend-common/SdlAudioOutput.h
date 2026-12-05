#pragma once
#include "frontend-common/AudioOutput.h"

// Saída de áudio com SDL2 (fila de amostras, sem callback).
// O header não inclui o SDL: só o .cpp depende da biblioteca.
class SdlAudioOutput : public AudioOutput
{
    public:
        ~SdlAudioOutput() override { close(); }

        bool open(uint32_t sampleRate, std::string* error = nullptr) override;
        void close() override;
        void setPaused(bool paused) override;
        void clear() override;

        void   queue(const int16_t* samples, size_t count) override;
        size_t queuedSamples() const override;

    private:
        uint32_t device = 0;    // SDL_AudioDeviceID
};
