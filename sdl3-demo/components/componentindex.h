#pragma once

#include "../framestage.h"

enum class ComponentIndex : uint32_t
{
    input,
    movement,
    physics,
    animation,
    camera,
    sprite,
    count
};

template <typename T>
concept Indexable = requires {
    { T::index() } -> std::same_as<uint32_t>;
    { T::stage() } -> std::same_as<FrameStage>;
};
