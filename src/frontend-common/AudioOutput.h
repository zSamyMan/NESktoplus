#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

// Contrato de saída de áudio dos frontends (PCM 16 bits mono)
class AudioOutput
{
    public:
        virtual ~AudioOutput() = default;

        virtual bool open(uint32_t sampleRate, std::string* error = nullptr) = 0;
        virtual void close() = 0;
        virtual void setPaused(bool paused) = 0;
        virtual void clear() = 0;                   // Descarta o que ainda não tocou

        virtual void   queue(const int16_t* samples, size_t count) = 0;
        virtual size_t queuedSamples() const = 0;   // Usado para sincronizar a emulação
};
