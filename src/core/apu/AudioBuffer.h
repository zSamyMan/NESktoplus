#pragma once
#include <cstdint>
#include <vector>

// Saída de áudio do núcleo, independente de biblioteca: recebe o nível da APU
// a cada ciclo da CPU e entrega amostras PCM 16 bits mono na taxa do frontend.
class AudioBuffer
{
    public:
        static constexpr double CPU_CLOCK_HZ = 1789773.0;     // NTSC

        explicit AudioBuffer(uint32_t sampleRate = 44100) { setSampleRate(sampleRate); }

        void     setSampleRate(uint32_t hz);
        uint32_t sampleRate() const { return rate; }

        void   addInput(float level);                   // Um ciclo da CPU, nível 0..1
        size_t drain(std::vector<int16_t>& out);        // Move as amostras prontas para "out"
        size_t pending() const { return samples.size(); }

    private:
        int16_t removeDc(float level);                  // Filtro passa-alta (~90 Hz)

        uint32_t rate = 44100;
        double   cyclesPerSample = 0.0;
        double   cycleCount = 0.0;
        double   accumulator = 0.0;
        uint32_t accumulated = 0;

        float    highPassFactor = 0.0f;
        float    previousIn  = 0.0f;
        float    previousOut = 0.0f;

        std::vector<int16_t> samples;
};
