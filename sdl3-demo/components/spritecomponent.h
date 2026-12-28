#pragma once

#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include "component.h"
#include "componentindex.h"

class SpriteComponent : public Component
{
public:
    int spriteFrame;
    glm::vec2 size;

    SpriteComponent(GameObject &owner) : Component(owner, stage())
    {
        spriteFrame = 0;
        texture = nullptr;
    }

    void update(float deltaTime) override;

    SDL_Texture *texture;

    static constexpr FrameStage stage()
    {
        return FrameStage::render;
    }

    static constexpr uint32_t index()
    {
        return static_cast<uint32_t>(ComponentIndex::sprite);
    }
};