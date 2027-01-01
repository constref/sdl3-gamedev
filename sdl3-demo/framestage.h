#pragma once

enum class FrameStage : uint32_t
{
    input,
    prePhysics,
    postPhysics,
    preRender,
    render,
    count
};
