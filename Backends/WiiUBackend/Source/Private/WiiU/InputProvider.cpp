#include "InputProvider.h"

#include "Input/InputUtils.h"

#include <vpad/input.h>

namespace Nightbird::WiiU
{
	namespace
	{
		struct Binding
		{
			uint32_t vpad;
			Input::Digital input;
		};

		constexpr Binding kButtons[] =
		{
			{ VPAD_BUTTON_A,		Input::Digital::Pad_A },
			{ VPAD_BUTTON_B,		Input::Digital::Pad_B },
			{ VPAD_BUTTON_X,		Input::Digital::Pad_X },
			{ VPAD_BUTTON_Y,		Input::Digital::Pad_Y },
			{ VPAD_BUTTON_L,		Input::Digital::Pad_L1 },
			{ VPAD_BUTTON_R,		Input::Digital::Pad_R1 },
			{ VPAD_BUTTON_ZL,		Input::Digital::Pad_L2 },
			{ VPAD_BUTTON_ZR,		Input::Digital::Pad_R2 },
			{ VPAD_BUTTON_STICK_L,	Input::Digital::Pad_L3 },
			{ VPAD_BUTTON_STICK_R,	Input::Digital::Pad_R3 },
			{ VPAD_BUTTON_PLUS,		Input::Digital::Pad_Start },
			{ VPAD_BUTTON_MINUS,	Input::Digital::Pad_Back },
			{ VPAD_BUTTON_HOME,		Input::Digital::Pad_Home },
			{ VPAD_BUTTON_UP,		Input::Digital::Pad_Up },
			{ VPAD_BUTTON_DOWN,		Input::Digital::Pad_Down },
			{ VPAD_BUTTON_LEFT,		Input::Digital::Pad_Left },
			{ VPAD_BUTTON_RIGHT,	Input::Digital::Pad_Right }
		};

		constexpr float kStickDeadzone = 0.15f;

		void ClearEdges(Input::State& state)
		{
			for (const auto& [vpad, input] : kButtons)
			{
				const size_t i = static_cast<size_t>(input);
				state.pressed[i] = false;
				state.released[i] = false;
			}
		}
	}

	void InputProvider::Poll(Input::State& state)
	{
		PollGamepad(state);
	}

	void InputProvider::PollGamepad(Input::State& state)
	{
		VPADStatus status{};
		VPADReadError error = VPAD_READ_SUCCESS;
		VPADRead(VPAD_CHAN_0, &status, 1, &error);

		if (error == VPAD_READ_NO_SAMPLES)
		{
			ClearEdges(state);
			return;
		}

		const bool valid = (error == VPAD_READ_SUCCESS);
		if (!valid)
			status = {};

		const uint32_t hold = valid ? status.hold : 0;

		for (const auto& [vpad, input] : kButtons)
			Input::UpdateDigital(state, input, (hold & vpad) != 0);
		
		state.axes1D[static_cast<size_t>(Input::Analog1D::Pad_LeftTrigger)] = (hold & VPAD_BUTTON_ZL) ? 1.0f : 0.0f;
		state.axes1D[static_cast<size_t>(Input::Analog1D::Pad_LeftTrigger)] = (hold & VPAD_BUTTON_ZL) ? 1.0f : 0.0f;

		const glm::vec2 left{ status.leftStick.x, status.leftStick.y };
		const glm::vec2 right{ status.rightStick.x, status.rightStick.y };

		state.axes2D[static_cast<size_t>(Input::Analog2D::Pad_LeftStick)] = Input::ApplyDeadzone(left, kStickDeadzone);
		state.axes2D[static_cast<size_t>(Input::Analog2D::Pad_RightStick)] = Input::ApplyDeadzone(right, kStickDeadzone);
	}
}
