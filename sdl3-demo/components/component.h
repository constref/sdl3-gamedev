#pragma once

enum class FrameStage : uint32_t
{
    prePhysics,
    postPhysics,
    preRender,
    render,
    count
};

struct GameObject;

class Component
{
protected:
    GameObject &owner;

public:
    Component(GameObject &owner) : owner(owner)
    {
    }
};

template<typename T>
concept UpdatableComponent = requires(T c, float dt)
{
    { T::index() } -> std::same_as<uint32_t>;
    { T::stage() } -> std::same_as<FrameStage>;
    { c.update(dt) } -> std::same_as<void>;
};
