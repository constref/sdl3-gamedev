#pragma once
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <vector>

#include "components/animationcomponent.h"

enum class PlayerState
{
    idle,
    running,
    jumping
};

enum class BulletState
{
    moving,
    colliding,
    inactive
};

enum class EnemyState
{
    shambling,
    damaged,
    dead
};

struct PlayerData
{
    PlayerState state;
    Timer weaponTimer;

    PlayerData() : weaponTimer(0.1f)
    {
        state = PlayerState::idle;
    }
};

struct LevelData
{
};
struct EnemyData
{
    EnemyState state;
    Timer damageTimer;
    int healthPoints;

    EnemyData() : state(EnemyState::shambling), damageTimer(0.5f)
    {
        healthPoints = 100;
    }
};

struct BulletData
{
    BulletState state;
    BulletData() : state(BulletState::moving) {}
};

union ObjectData
{
    PlayerData player;
    LevelData level;
    EnemyData enemy;
    BulletData bullet;
};

enum class ObjectType
{
    player,
    level,
    enemy,
    bullet,
    package
};

struct GameObject
{
    ObjectType type;
    ObjectData data;
    glm::vec2 position, velocity, acceleration;
    bool contacts[4]; // Top, Right, Bottom, Left
    float direction;
    float maxSpeedX;
    SDL_Texture *texture;
    bool dynamic;
    bool grounded;
    SDL_FRect collider;
    Timer flashTimer;
    bool shouldFlash;
    float gravityFactor;

    // shared data
    int spriteFrame;

    std::array<Component *, static_cast<uint32_t>(ComponentIndex::count)> attachedComponents{};

    template <typename T>
    void addComponent(T *component)
    {
        static_assert(UpdatableComponent<T>, "Valid component was not provided");
        attachedComponents[T::index()] = component;
    }

    template <typename T>
    T *getComponent()
    {
        return static_cast<T *>(attachedComponents[T::index()]);
    }

    GameObject() : data{.level = LevelData()}, collider{0}, flashTimer(0.05f), contacts{false}
    {
        type = ObjectType::level;
        direction = 1;
        maxSpeedX = 0;
        position = velocity = acceleration = glm::vec2(0);
        texture = nullptr;
        dynamic = false;
        grounded = false;
        shouldFlash = false;
        gravityFactor = 1;
        spriteFrame = 1;
    }
};
