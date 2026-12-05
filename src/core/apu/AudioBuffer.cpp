#include "core/apu/AudioBuffer.h"

#include <algorithm>
#include <cmath>

void AudioBuffer::setSampleRate(uint32_t hz)
{
    rate = hz;
    cyclesPerSample = CPU_CLOCK_HZ / hz;

    const float rc = 1.0f / (2.0f * 3.14159265f * 90.0f);
    const float dt = 1.0f / hz;
    highPassFactor = rc / (rc + dt);
}

// Cada amostra é a média dos níveis dos ciclos que ela cobre
void AudioBuffer::addInput(float level)
{
    accumulator += level;
    accumulated++;
    cycleCount  += 1.0;

    if (cycleCount >= cyclesPerSample)
    {
        cycleCount -= cyclesPerSample;
        samples.push_back(removeDc(float(accumulator / accumulated)));
        if (samples.size() > rate)                  // Ninguém consumindo: descarta o mais antigo
            samples.erase(samples.begin(), samples.begin() + rate / 2);
        accumulator = 0.0;
        accumulated = 0;
    }
}

size_t AudioBuffer::drain(std::vector<int16_t>& out)
{
    size_t count = samples.size();
    out.insert(out.end(), samples.begin(), samples.end());
    samples.clear();
    return count;
}

int16_t AudioBuffer::removeDc(float level)
{
    float filtered = highPassFactor * (previousOut + level - previousIn);
    previousIn  = level;
    previousOut = filtered;
    return int16_t(std::clamp(filtered, -1.0f, 1.0f) * 32767.0f);
}
