#pragma once

#include <glm/glm.hpp>
#include "gameworld.h"

class GameState
{
    GameState()
    {
        playerId = 0;
        mapViewport = {};
        mapSize = {};
        mapTileSize = {};
        bg2Scroll = bg3Scroll = bg4Scroll = 0;
        debugMode = false;
    }

public:
    GameWorld gameWorld;
    std::vector<std::vector<GameObjectId>> layers;
    std::vector<GameObjectId> bullets;
    GameObjectId playerId;
    SDL_FRect mapViewport;
    glm::vec2 mapSize;
    glm::vec2 mapTileSize;
    float bg2Scroll, bg3Scroll, bg4Scroll;
    bool debugMode;

    GameObject &player()
    {
        return gameWorld.getObject(playerId);
    }

    static GameState &instance()
    {
        static GameState gs;
        return gs;
    }
};
