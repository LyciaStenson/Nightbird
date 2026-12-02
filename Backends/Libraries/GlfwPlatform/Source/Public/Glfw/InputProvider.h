#pragma once

#include "Input/InputProvider.h"

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

namespace Nightbird::Glfw
{
	class InputProvider : public Input::Provider
	{
	public:
		InputProvider(GLFWwindow* window);
		~InputProvider() override;

		InputProvider(const InputProvider&) = delete;
		InputProvider& operator=(const InputProvider&) = delete;

		void Poll(Input::State& state) override;

	private:
		GLFWwindow* m_Window;
		GLFWscrollfun m_PrevScrollCallback = nullptr;

		float m_ScrollDelta = 0.0f;

		glm::vec2 m_LastCursor{ 0.0f };
		bool m_HasLastCursor = false;

		void PollKeyboard(Input::State& state);
		void PollMouse(Input::State& state);
		void PollGamepad(Input::State& state);

		static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);
	};
}
