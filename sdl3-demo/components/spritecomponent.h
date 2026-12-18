#pragma once

#include <SDL3/SDL.h>
#include "component.h"
#include "componentindex.h"

class SpriteComponent : public Component
{
    int spriteFrame;

public:
    SpriteComponent(GameObject &owner) : Component(owner)
    {
        spriteFrame = 1;
    }

    void update(float deltaTime);

    SDL_Texture *texture;
    SDL_FRect srcRect;

    static constexpr FrameStage stage()
    {
        return FrameStage::render;
    }

    static constexpr uint32_t index()
    {
        return static_cast<uint32_t>(ComponentIndex::sprite);
    }

    void setSpriteFrame(int frame)
    {
        spriteFrame = frame;
    }
};