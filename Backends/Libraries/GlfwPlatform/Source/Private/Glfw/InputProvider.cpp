#include "Glfw/InputProvider.h"

#include <unordered_map>

namespace Nightbird::Glfw
{
	namespace
	{
		struct Binding
		{
			int glfw;
			Input::Digital input;
		};

		constexpr Binding kKeys[] =
		{
			{ GLFW_KEY_SPACE,			Input::Digital::Key_Space },
			{ GLFW_KEY_ENTER,			Input::Digital::Key_Enter },
			{ GLFW_KEY_ESCAPE,			Input::Digital::Key_Escape },
			{ GLFW_KEY_LEFT,			Input::Digital::Key_Left },
			{ GLFW_KEY_RIGHT,			Input::Digital::Key_Right },
			{ GLFW_KEY_UP,				Input::Digital::Key_Up },
			{ GLFW_KEY_DOWN,			Input::Digital::Key_Down },
			{ GLFW_KEY_LEFT_SHIFT,		Input::Digital::Key_Shift },
			{ GLFW_KEY_LEFT_CONTROL,	Input::Digital::Key_Ctrl },
			{ GLFW_KEY_LEFT_ALT,		Input::Digital::Key_Alt }
		};

		constexpr Binding kMouseButtons[] =
		{
			{ GLFW_MOUSE_BUTTON_LEFT,	Input::Digital::Mouse_Left },
			{ GLFW_MOUSE_BUTTON_RIGHT,	Input::Digital::Mouse_Right },
			{ GLFW_MOUSE_BUTTON_MIDDLE,	Input::Digital::Mouse_Middle }
		};

		constexpr Binding kPadButtons[] =
		{
			{ GLFW_GAMEPAD_BUTTON_A,			Input::Digital::Pad_A },
			{ GLFW_GAMEPAD_BUTTON_B,			Input::Digital::Pad_B },
			{ GLFW_GAMEPAD_BUTTON_X,			Input::Digital::Pad_X },
			{ GLFW_GAMEPAD_BUTTON_Y,			Input::Digital::Pad_Y },
			{ GLFW_GAMEPAD_BUTTON_LEFT_BUMPER,	Input::Digital::Pad_L1 },
			{ GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER,	Input::Digital::Pad_R1 },
			{ GLFW_GAMEPAD_BUTTON_LEFT_THUMB,	Input::Digital::Pad_L3 },
			{ GLFW_GAMEPAD_BUTTON_RIGHT_THUMB,	Input::Digital::Pad_R3 },
			{ GLFW_GAMEPAD_BUTTON_START,		Input::Digital::Pad_Start },
			{ GLFW_GAMEPAD_BUTTON_BACK,			Input::Digital::Pad_Back },
			{ GLFW_GAMEPAD_BUTTON_GUIDE,		Input::Digital::Pad_Home },
			{ GLFW_GAMEPAD_BUTTON_DPAD_UP,		Input::Digital::Pad_Up },
			{ GLFW_GAMEPAD_BUTTON_DPAD_DOWN,	Input::Digital::Pad_Down },
			{ GLFW_GAMEPAD_BUTTON_DPAD_LEFT,	Input::Digital::Pad_Left },
			{ GLFW_GAMEPAD_BUTTON_DPAD_RIGHT,	Input::Digital::Pad_Right },
		};

		constexpr float kStickDeadzone = 0.15f;
		constexpr float kTriggerPressThreshold = 0.5f;

		Input::Digital Offset(Input::Digital base, int n)
		{
			return static_cast<Input::Digital>(static_cast<uint16_t>(base) + n);
		}

		void UpdateDigital(Input::State& state, Input::Digital input, bool isDown)
		{
			if (input == Input::Digital::COUNT)
				return;

			const size_t i = static_cast<size_t>(input);
			const bool wasDown = state.down[i];

			state.down[i] = isDown;
			state.pressed[i] = isDown && !wasDown;
			state.released[i] = !isDown && wasDown;
		}

		glm::vec2 ApplyDeadzone(glm::vec2 vec, float deadzone)
		{
			const float len = glm::length(vec);
			if (len < deadzone)
				return { 0.0f, 0.0f };

			const float scaled = glm::min((len - deadzone) / (1.0f - deadzone), 1.0f);
			return vec * (scaled / len);
		}

		std::unordered_map<GLFWwindow*, InputProvider*>& Instances()
		{
			static std::unordered_map<GLFWwindow*, InputProvider*> instances;
			return instances;
		}
	}

	InputProvider::InputProvider(GLFWwindow* window)
		: m_Window(window)
	{
		Instances()[window] = this;
		m_PrevScrollCallback = glfwSetScrollCallback(window, &InputProvider::ScrollCallback);

		//glfwSetWindowUserPointer(window, this);

		//glfwSetScrollCallback(
			//window,
			//[](GLFWwindow* window, double xoffset, double yoffset)
			//{
				//auto* self = static_cast<InputProvider*>(glfwGetWindowUserPointer(window));
				//self->m_ScrollDelta += static_cast<float>(yoffset);
			//}
		//);
	}

	InputProvider::~InputProvider()
	{
		glfwSetScrollCallback(m_Window, m_PrevScrollCallback);
		Instances().erase(m_Window);
	}

	void InputProvider::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
	{
		auto& instances = Instances();
		auto it = instances.find(window);
		if (it == instances.end())
			return;

		InputProvider* self = it->second;
		self->m_ScrollDelta = static_cast<float>(yoffset);

		if (self->m_PrevScrollCallback)
			self->m_PrevScrollCallback(window, xoffset, yoffset);
	}

	void InputProvider::Poll(Input::State& state)
	{
		PollKeyboard(state);
		PollMouse(state);
		PollGamepad(state);
	}

	void InputProvider::PollKeyboard(Input::State& state)
	{
		for (const auto& [glfwKey, input] : kKeys)
			UpdateDigital(state, input, glfwGetKey(m_Window, glfwKey) == GLFW_PRESS);

		for (int i = 0; i < 26; ++i)
			UpdateDigital(state, Offset(Input::Digital::Key_A, i), glfwGetKey(m_Window, GLFW_KEY_A + i) == GLFW_PRESS);

		for (int i = 0; i < 10; ++i)
			UpdateDigital(state, Offset(Input::Digital::Key_0, i), glfwGetKey(m_Window, GLFW_KEY_0 + i) == GLFW_PRESS);
	}
	
	void InputProvider::PollMouse(Input::State& state)
	{
		for (const auto& [glfwButton, input] : kMouseButtons)
			UpdateDigital(state, input, glfwGetMouseButton(m_Window, glfwButton) == GLFW_PRESS);
		
		state.axes1D[static_cast<size_t>(Input::Analog1D::Mouse_Wheel)] = m_ScrollDelta;
		m_ScrollDelta = 0.0f;

		double x, y;
		glfwGetCursorPos(m_Window, &x, &y);
		const glm::vec2 position{ static_cast<float>(x), static_cast<float>(y) };

		const glm::vec2 delta = m_HasLastCursor ? position - m_LastCursor : glm::vec2{ 0.0f };
		m_LastCursor = position;
		m_HasLastCursor = true;
		
		state.axes2D[static_cast<size_t>(Input::Analog2D::Mouse_Position)] = position;
		state.axes2D[static_cast<size_t>(Input::Analog2D::Mouse_Delta)] = delta;
	}
	
	void InputProvider::PollGamepad(Input::State& state)
	{
		GLFWgamepadstate pad{};
		const bool connected = glfwJoystickIsGamepad(GLFW_JOYSTICK_1) && glfwGetGamepadState(GLFW_JOYSTICK_1, &pad);
		
		for (const auto& [glfwButton, input] : kPadButtons)
			UpdateDigital(state, input, connected && pad.buttons[glfwButton] == GLFW_PRESS);
		
		const float leftTrigger = connected ? (pad.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] + 1.0f) * 0.5f : 0.0f;
		const float rightTrigger = connected ? (pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] + 1.0f) * 0.5f : 0.0f;
		
		state.axes1D[static_cast<size_t>(Input::Analog1D::Pad_LeftTrigger)] = leftTrigger;
		state.axes1D[static_cast<size_t>(Input::Analog1D::Pad_RightTrigger)] = rightTrigger;

		UpdateDigital(state, Input::Digital::Pad_L2, leftTrigger > kTriggerPressThreshold);
		UpdateDigital(state, Input::Digital::Pad_R2, rightTrigger > kTriggerPressThreshold);

		const glm::vec2 left{ pad.axes[GLFW_GAMEPAD_AXIS_LEFT_X], -pad.axes[GLFW_GAMEPAD_AXIS_LEFT_Y] };
		const glm::vec2 right{ pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_X], -pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y] };

		state.axes2D[static_cast<size_t>(Input::Analog2D::Pad_LeftStick)] = ApplyDeadzone(left, kStickDeadzone);
		state.axes2D[static_cast<size_t>(Input::Analog2D::Pad_RightStick)] = ApplyDeadzone(right, kStickDeadzone);
	}
}
