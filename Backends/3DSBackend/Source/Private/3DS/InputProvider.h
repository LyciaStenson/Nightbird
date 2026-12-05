#pragma once

#include "Input/InputProvider.h"
#include "Input/InputState.h"

namespace Nightbird::N3DS
{
	class InputProvider : public Input::Provider
	{
	public:
		InputProvider();
		~InputProvider() override;

		InputProvider(const InputProvider&) = delete;
		InputProvider& operator=(const InputProvider&) = delete;

		void Poll(Input::State& state) override;

	private:
		bool m_HasCStick = false;
	};
}
