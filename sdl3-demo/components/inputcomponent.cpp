#include "inputcomponent.h"
#include "../gamestate.h"

InputComponent::InputComponent(GameObject &owner) : Component(owner, stage())
{
    keymap.resize(256);
}

void InputComponent::update(float deltaTime)
{
    const float JUMP_FORCE = -200.0f;

    for (InputEvent &e : GameState::instance().inputEvents)
    {
        if (std::holds_alternative<KeyEvent>(e))
        {
            KeyEvent &keyEvent = std::get<KeyEvent>(e);
            if (keyEvent.scancode == SDL_SCANCODE_K && keyEvent.isDown && owner.grounded)
            {
                switch (owner.data.player.state)
                {

                    case PlayerState::idle:
                    case PlayerState::running:
                    {
                        owner.velocity.y += JUMP_FORCE;
                        owner.data.player.state = PlayerState::jumping;
                    }
                }
            }
        }
    }
    GameState::instance().inputEvents.clear();
}
