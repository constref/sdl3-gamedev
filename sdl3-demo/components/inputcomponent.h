#pragma once

#include <vector>
#include "component.h"
#include "inputevent.h"

class InputComponent : public Component
{
public:
    std::vector<uint32_t> keymap;

    InputComponent(GameObject &owner);
    void update(float deltaTime) override;

    static constexpr FrameStage stage()
    {
        return FrameStage::input;
    }
    static constexpr uint32_t index()
    {
        return static_cast<uint32_t>(ComponentIndex::input);
    }
};