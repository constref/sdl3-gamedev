#include "spritecomponent.h"

#include "../gameobject.h"
#include "../gamestate.h"
#include "../sdlstate.h"
#include <SDL3/SDL.h>

void SpriteComponent::update(float deltaTime)
{
    SDLState &state = SDLState::instance();
    GameState &gs = GameState::instance();

    SDL_FRect src{.x = 0, .y = 0, .w = size.x, .h = size.y};
    src.x = spriteFrame * size.x;
    src.y = 0;

    SDL_FRect dst{
        .x = owner.position.x - gs.mapViewport.x,
        .y = owner.position.y - gs.mapViewport.y,
        .w = size.x, .h = size.y};

    SDL_FlipMode flipMode = owner.direction == -1 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    if (!owner.shouldFlash)
    {
        SDL_RenderTextureRotated(state.renderer, texture, &src, &dst, 0, nullptr, flipMode);
    }
    else
    {
        // flash object with a redish tint
        SDL_SetTextureColorModFloat(texture, 2.5f, 1.0f, 1.0f);
        SDL_RenderTextureRotated(state.renderer, texture, &src, &dst, 0, nullptr, flipMode);
        SDL_SetTextureColorModFloat(texture, 1.0f, 1.0f, 1.0f);

        if (owner.flashTimer.step(deltaTime))
        {
            owner.shouldFlash = false;
        }
    }

    // if (gs.debugMode)
    //{
    //     SDL_FRect rectA{.x = obj.position.x + obj.collider.x - gs.mapViewport.x,
    //                     .y = obj.position.y + obj.collider.y - gs.mapViewport.y,
    //                     .w = obj.collider.w,
    //                     .h = obj.collider.h};
    //     SDL_SetRenderDrawBlendMode(state.renderer, SDL_BLENDMODE_BLEND);

    //    SDL_SetRenderDrawColor(state.renderer, 255, 0, 0, 150);
    //    SDL_RenderFillRect(state.renderer, &rectA);
    //    SDL_FRect sensor{.x = obj.position.x + obj.collider.x - gs.mapViewport.x,
    //                     .y = obj.position.y + obj.collider.y + obj.collider.h - gs.mapViewport.y,
    //                     .w = obj.collider.w,
    //                     .h = 1};
    //    SDL_SetRenderDrawColor(state.renderer, 0, 0, 255, 150);
    //    SDL_RenderFillRect(state.renderer, &sensor);

    //    SDL_SetRenderDrawBlendMode(state.renderer, SDL_BLENDMODE_NONE);
    //}
}
