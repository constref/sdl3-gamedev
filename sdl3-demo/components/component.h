#pragma once

#include <concepts>

struct GameObject;

enum class FrameStage : uint32_t
{
    prePhysics,
    postPhysics,
    preRender,
    render,
    count
};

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

template <typename T>
concept Indexable = requires {
    { T::index() } -> std::same_as<uint32_t>;
    { T::stage() } -> std::same_as<FrameStage>;
};
