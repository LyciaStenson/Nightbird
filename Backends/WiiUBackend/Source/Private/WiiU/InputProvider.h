#pragma once

#include "Input/InputProvider.h"
#include "Input/InputState.h"

namespace Nightbird::WiiU
{
	class InputProvider : public Input::Provider
	{
	public:
		InputProvider() = default;
		~InputProvider() override = default;

		void Poll(Input::State& state) override;

	private:
		void PollGamepad(Input::State& state);
	};
}
