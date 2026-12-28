#pragma once

#include <vector>

#include "../animation.h"
#include "component.h"
#include "componentindex.h"
#include "../gameobject.h"
#include "spritecomponent.h"

class AnimationComponent : public Component
{
public:
	std::vector<Animation> animations;
	int currentAnimation;

	AnimationComponent(GameObject &owner) : Component(owner, stage())
	{
		currentAnimation = -1;
	}

	void update(float deltaTime) override
	{
		if (currentAnimation != -1)
		{
			animations[currentAnimation].step(deltaTime);
			SpriteComponent *spriteComp = owner.getComponent<SpriteComponent>();
			if (spriteComp)
			{
				spriteComp->spriteFrame = animations[currentAnimation].currentFrame();
			}
		}
	}

	static constexpr FrameStage stage()
	{
		return FrameStage::preRender;
	}

	static constexpr uint32_t index()
	{
		return static_cast<uint32_t>(ComponentIndex::animation);
	}
};