#include "frontend-common/SdlAudioOutput.h"

// Só usamos o áudio do SDL: sem isto, no Windows o SDL.h renomeia o main()
// da aplicação e exige a biblioteca SDL2main
#define SDL_MAIN_HANDLED
#include <SDL.h>

bool SdlAudioOutput::open(uint32_t sampleRate, std::string* error)
{
    close();

    // Por padrão o SDL captura SIGINT/SIGTERM e os transforma em SDL_QUIT; como
    // não lemos eventos do SDL, o processo ignoraria pedidos de encerramento
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
    {
        if (error) *error = SDL_GetError();
        return false;
    }

    SDL_AudioSpec wanted{};
    wanted.freq     = int(sampleRate);
    wanted.format   = AUDIO_S16SYS;
    wanted.channels = 1;
    wanted.samples  = 512;

    device = SDL_OpenAudioDevice(nullptr, 0, &wanted, nullptr, 0);
    if (device == 0)
    {
        if (error) *error = SDL_GetError();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    SDL_PauseAudioDevice(device, 0);
    return true;
}

void SdlAudioOutput::close()
{
    if (device == 0) return;
    SDL_CloseAudioDevice(device);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    device = 0;
}

void SdlAudioOutput::setPaused(bool paused)
{
    if (device != 0)
        SDL_PauseAudioDevice(device, paused ? 1 : 0);
}

void SdlAudioOutput::clear()
{
    if (device != 0)
        SDL_ClearQueuedAudio(device);
}

void SdlAudioOutput::queue(const int16_t* samples, size_t count)
{
    if (device != 0 && count > 0)
        SDL_QueueAudio(device, samples, Uint32(count * sizeof(int16_t)));
}

size_t SdlAudioOutput::queuedSamples() const
{
    return device != 0 ? SDL_GetQueuedAudioSize(device) / sizeof(int16_t) : 0;
}
