#pragma once

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

struct SDLState
{
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    MIX_Mixer *mixer = nullptr;
    MIX_Track *trackMusic = nullptr;
    uint64_t musicPosition = 0;
    std::array<MIX_Track *, 16> tracks{};
    uint16_t nextTrackIdx = 0;

    int width, height, logW, logH;
    const bool *keys;
    bool fullscreen;

    static SDLState &instance()
    {
        static SDLState state;
        return state;
    }

private:
    SDLState() : keys(SDL_GetKeyboardState(nullptr))
    {
        fullscreen = false;
    }
};
