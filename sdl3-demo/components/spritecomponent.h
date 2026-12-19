#pragma once

#include <SDL3/SDL.h>
#include "component.h"
#include "componentindex.h"

class SpriteComponent : public Component
{
public:
    int spriteFrame;

    SpriteComponent(GameObject &owner) : Component(owner), srcRect{}
    {
        spriteFrame = 0;
        texture = nullptr;
    }

    void update(float deltaTime) override;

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
};