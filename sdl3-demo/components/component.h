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

public:
    Component(GameObject &owner) : owner(owner)
    {
    }

    virtual void update(float deltaTime) = 0;
};

template<typename T>
concept Indexable = requires
{
    { T::index() } -> std::same_as<uint32_t>;
    { T::stage() } -> std::same_as<FrameStage>;
};
