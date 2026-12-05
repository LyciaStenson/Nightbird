#include "3DS/InputProvider.h"

#include "Input/InputUtils.h"

#include <3ds.h>

namespace Nightbird::N3DS
{
	namespace
	{
		struct Binding
		{
			u32 key;
			Input::Digital input;
		};

		constexpr Binding kButtons[] =
		{
			{ KEY_A,		Input::Digital::Pad_A },
			{ KEY_B,		Input::Digital::Pad_B },
			{ KEY_X,		Input::Digital::Pad_X },
			{ KEY_Y,		Input::Digital::Pad_Y },
			{ KEY_L,		Input::Digital::Pad_L1 },
			{ KEY_R,		Input::Digital::Pad_R1 },
			{ KEY_ZL,		Input::Digital::Pad_L2 },
			{ KEY_ZR,		Input::Digital::Pad_R2 },
			{ KEY_START,	Input::Digital::Pad_Start },
			{ KEY_SELECT,	Input::Digital::Pad_Back },
			{ KEY_DUP,		Input::Digital::Pad_Up },
			{ KEY_DDOWN,	Input::Digital::Pad_Down },
			{ KEY_DLEFT,	Input::Digital::Pad_Left },
			{ KEY_DRIGHT,	Input::Digital::Pad_Right }
		};

		constexpr float kCirclePadMax = 156.0f;
		constexpr float kCStickMax = 146.0f;

		constexpr float kStickDeadzone = 0.15f;

		glm::vec2 NormalizeStick(const circlePosition& pos, float max)
		{
			return
			{
				glm::clamp(static_cast<float>(pos.dx) / max, -1.0f, 1.0f),
				glm::clamp(static_cast<float>(pos.dy) / max, -1.0f, 1.0f)
			};
		}
	}

	InputProvider::InputProvider()
	{
		bool isNew3DS = false;

		if (R_SUCCEEDED(APT_CheckNew3DS(&isNew3DS)) && isNew3DS)
			m_HasCStick = R_SUCCEEDED(irrstInit());
	}

	InputProvider::~InputProvider()
	{
		if (m_HasCStick)
			irrstExit();
	}

	void InputProvider::Poll(Input::State& state)
	{
		const u32 held = hidKeysHeld();
		
		for (const auto& [key, input] : kButtons)
			Input::UpdateDigital(state, input, (held & key) != 0);

		state.axes1D[static_cast<size_t>(Input::Analog1D::Pad_LeftTrigger)] = (held & KEY_ZL) ? 1.0f : 0.0f;
		state.axes1D[static_cast<size_t>(Input::Analog1D::Pad_RightTrigger)] = (held & KEY_ZR) ? 1.0f : 0.0f;
		
		circlePosition circlePad{};
		hidCircleRead(&circlePad);

		state.axes2D[static_cast<size_t>(Input::Analog2D::Pad_LeftStick)] = Input::ApplyDeadzone(NormalizeStick(circlePad, kCirclePadMax), kStickDeadzone);

		glm::vec2 rightStick{ 0.0f };

		if (m_HasCStick)
		{
			irrstScanInput();

			circlePosition cStick{};
			irrstCstickRead(&cStick);

			rightStick = Input::ApplyDeadzone(NormalizeStick(cStick, kCStickMax), kStickDeadzone);
		}

		state.axes2D[static_cast<size_t>(Input::Analog2D::Pad_RightStick)] = rightStick;
	}
}
