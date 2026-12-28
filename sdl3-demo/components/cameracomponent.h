#pragma once

#include "component.h"
#include "../gamestate.h"
#include <glm/glm.hpp>

class CameraComponent : public Component
{
public:
    CameraComponent(GameObject &owner) : Component(owner, stage())
    {
    }

    void update(float deltaTime) override
    {
        GameState &gs = GameState::instance();
        auto *spriteComp = owner.getComponent<SpriteComponent>();
        gs.mapViewport.x = (owner.position.x + spriteComp->size.x / 2) - gs.mapViewport.w / 2;
        gs.mapViewport.y = gs.mapSize.y * gs.mapTileSize.y - gs.mapViewport.h;
    }

    static constexpr FrameStage stage()
    {
        return FrameStage::preRender;
    }

    static constexpr uint32_t index()
    {
        return static_cast<uint32_t>(ComponentIndex::camera);
    }
};