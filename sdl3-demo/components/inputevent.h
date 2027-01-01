#pragma once

#include <variant>

struct KeyEvent
{
	int scancode;
	bool isDown;
};

using InputEvent = std::variant<KeyEvent>;
