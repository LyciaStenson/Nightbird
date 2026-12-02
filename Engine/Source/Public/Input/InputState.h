#pragma once

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace Nightbird::Input
{
	enum class Digital : uint16_t
	{
		Key_Space, Key_Enter, Key_Escape,
		Key_Left, Key_Right, Key_Up, Key_Down,
		Key_Shift, Key_Ctrl, Key_Alt,
		Key_0, Key_1, Key_2, Key_3, Key_4, Key_5, Key_6, Key_7, Key_8, Key_9,
		Key_A, Key_B, Key_C, Key_D, Key_E, Key_F, Key_G, Key_H, Key_I, Key_J, Key_K, Key_L, Key_M, Key_N, Key_O, Key_P, Key_Q, Key_R, Key_S, Key_T, Key_U, Key_V, Key_W, Key_X, Key_Y, Key_Z,
		Mouse_Left, Mouse_Right, Mouse_Middle,
		Pad_A, Pad_B, Pad_X, Pad_Y,
		Pad_L1, Pad_R1,
		Pad_L2, Pad_R2,
		Pad_L3, Pad_R3,
		Pad_Start, Pad_Back, Pad_Home,
		Pad_Up, Pad_Down, Pad_Left, Pad_Right,
		COUNT,

		// Aliases
		Pad_L = Pad_L1, Pad_R = Pad_R1,
		Pad_ZL = Pad_L2, Pad_ZR = Pad_R2,
		Pad_Plus = Pad_Start,
		Pad_Minus = Pad_Back,
		Pad_Select = Pad_Back
	};
	
	enum class Analog1D : uint16_t
	{
		Mouse_Wheel,
		Pad_LeftTrigger,
		Pad_RightTrigger,
		COUNT
	};

	enum class Analog2D : uint16_t
	{
		Mouse_Position,
		Mouse_Delta,
		Pad_LeftStick,
		Pad_RightStick,
		COUNT
	};

	struct State
	{
		std::array<bool, static_cast<size_t>(Digital::COUNT)> down{};
		std::array<bool, static_cast<size_t>(Digital::COUNT)> pressed{};
		std::array<bool, static_cast<size_t>(Digital::COUNT)> released{};
		
		std::array<float, static_cast<size_t>(Analog1D::COUNT)> axes1D{};
		std::array<glm::vec2, static_cast<size_t>(Analog2D::COUNT)> axes2D{};
	};
}
