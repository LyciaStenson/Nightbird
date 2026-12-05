#pragma once

#include "Input/InputState.h"

#include <glm/glm.hpp>

#include <cstddef>

namespace Nightbird::Input
{
	inline void UpdateDigital(State& state, Digital input, bool isDown)
	{
		if (input == Digital::COUNT)
			return;

		const size_t i = static_cast<size_t>(input);
		const bool wasDown = state.down[i];

		state.down[i] = isDown;
		state.pressed[i] = isDown && !wasDown;
		state.released[i] = !isDown && wasDown;
	}

	inline glm::vec2 ApplyDeadzone(glm::vec2 vec, float deadzone = 0.15f)
	{
		const float len = glm::length(vec);
		if (len <= deadzone)
			return { 0.0f, 0.0f };

		const float scaled = glm::min((len - deadzone) / (1.0f - deadzone), 1.0f);
		return vec * (scaled / len);
	}
}
