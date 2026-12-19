#pragma once

#include <vector>

#include "gameobject.h"

using GameObjectId = uint32_t;

class GameWorld
{
	std::vector<GameObject> objects;
	uint32_t nextIndex;

public:
	GameWorld()
	{
		objects.resize(10000);
		nextIndex = 0;
	}

	std::tuple<GameObjectId, GameObject&> createObject()
	{
		objects[++nextIndex] = GameObject();
		return { nextIndex, objects[nextIndex] };
	}

	GameObject &getObject(GameObjectId id)
	{
		return objects[id];
	}
};