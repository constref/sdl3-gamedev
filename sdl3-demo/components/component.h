#pragma once

#include <concepts>
#include "../gameobject.h"
#include "../framestage.h"

class Component
{
protected:
    GameObject &owner;
    FrameStage stage;

public:
    Component(GameObject &owner, FrameStage stage) : owner(owner)
    {
        this->stage = stage;
    }

    virtual void update(float deltaTime) = 0;

    FrameStage executionStage() const
    {
        return stage;
    }
};
