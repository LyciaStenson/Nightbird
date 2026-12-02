#include "Windows/SceneViewWindow.h"

#include "EditorContext.h"
#include "EditorUIBackend.h"

#include "Core/Engine.h"
#include "Core/Renderer.h"
#include "Core/RenderSurface.h"
#include "Core/Scene.h"
#include "Core/SceneObject.h"
#include "Core/Camera.h"
#include "Core/Log.h"

NB_REFLECT_NO_FIELDS(Nightbird::Editor::SceneViewWindow, NB_PARENT(Nightbird::Editor::ViewWindow), NB_NO_FACTORY)

namespace Nightbird::Editor
{
	namespace
	{
		constexpr float kGamepadLookSpeed = 2.5f;

		constexpr float kMinMovementSpeed = 1.0f;
		constexpr float kMaxMovementSpeed = 30.0f;
	}

	SceneViewWindow::SceneViewWindow(EditorContext& context, bool open)
		: ViewWindow(context, "Scene View", open)
	{
		m_Camera = std::make_unique<Core::Camera>();
	}

	Core::Camera* SceneViewWindow::GetCamera()
	{
		return m_Camera.get();
	}

	void SceneViewWindow::OnRender()
	{
		static bool rightMouseHeld = false;
		static bool firstFrame = true;

		auto& inputSystem = m_Context.GetEngine().GetInputSystem();
		const float deltaTime = m_Context.GetEngine().GetDeltaTime();

		if (ImGui::IsWindowHovered() && inputSystem.WasPressed(Input::Digital::Mouse_Right))
		{
			rightMouseHeld = true;
			firstFrame = true;
		}

		if (inputSystem.WasReleased(Input::Digital::Mouse_Right))
			rightMouseHeld = false;

		const bool mouseAndKeyboardActive = rightMouseHeld && inputSystem.IsDown(Input::Digital::Mouse_Right);

		glm::vec3 move(0.0f);
		float yawDelta = 0.0f;
		float pitchDelta = 0.0f;
		float speedChange = 0.0f;

		if (mouseAndKeyboardActive)
		{
			ImVec2 mousePos = ImGui::GetMousePos();

			if (firstFrame)
			{
				m_LastX = mousePos.x;
				m_LastY = mousePos.y;
				firstFrame = false;
			}

			speedChange += inputSystem.GetAxis1D(Input::Analog1D::Mouse_Wheel);

			if (inputSystem.IsDown(Input::Digital::Key_W))
				move.z += 1.0f;
			if (inputSystem.IsDown(Input::Digital::Key_S))
				move.z -= 1.0f;
			if (inputSystem.IsDown(Input::Digital::Key_D))
				move.x += 1.0f;
			if (inputSystem.IsDown(Input::Digital::Key_A))
				move.x -= 1.0f;
			if (inputSystem.IsDown(Input::Digital::Key_E))
				move.y += 1.0f;
			if (inputSystem.IsDown(Input::Digital::Key_Q))
				move.y -= 1.0f;

			float deltaX = m_LastX - mousePos.x;
			float deltaY = m_LastY - mousePos.y;

			m_LastX = mousePos.x;
			m_LastY = mousePos.y;

			yawDelta += deltaX * m_LookSensitivity;
			pitchDelta += deltaY * m_LookSensitivity;
		}
		
		{
			const glm::vec2 leftStick = inputSystem.GetAxis2D(Input::Analog2D::Pad_LeftStick);
			const glm::vec2 rightStick = inputSystem.GetAxis2D(Input::Analog2D::Pad_RightStick);
			
			const float leftTrigger = inputSystem.GetAxis1D(Input::Analog1D::Pad_LeftTrigger);
			const float rightTrigger = inputSystem.GetAxis1D(Input::Analog1D::Pad_RightTrigger);
			
			move.x += leftStick.x;
			move.z += leftStick.y;
			move.y += rightTrigger - leftTrigger;
			
			yawDelta -= rightStick.x * kGamepadLookSpeed * deltaTime;
			pitchDelta += rightStick.y * kGamepadLookSpeed * deltaTime;
			
			if (inputSystem.WasPressed(Input::Digital::Pad_R1))
				speedChange += 1.0f;
			if (inputSystem.WasPressed(Input::Digital::Pad_L1))
				speedChange -= 1.0f;
		}
		
		m_MovementSpeed = glm::clamp(m_MovementSpeed + speedChange, kMinMovementSpeed, kMaxMovementSpeed);
		
		if (glm::length(move) > 1.0f)
			move = glm::normalize(move);
		
		const glm::quat rotation = m_Camera->m_Transform.rotation;
		glm::vec3 forward = rotation * glm::vec3(0.0f, 0.0f, -1.0f);
		glm::vec3 right = rotation * glm::vec3(1.0f, 0.0f, 0.0f);
		glm::vec3 up = rotation * glm::vec3(0.0f, 1.0f, 0.0f);

		const glm::vec3 worldMove = right * move.x + up * move.y + forward * move.z;
		m_Camera->m_Transform.position += worldMove * m_MovementSpeed * deltaTime;

		if (yawDelta != 0.0f || pitchDelta != 0.0f)
		{
			glm::quat pitchQuat = glm::angleAxis(pitchDelta, right);
			glm::quat yawQuat = glm::angleAxis(yawDelta, glm::vec3(0.0f, 1.0f, 0.0f));

			m_Camera->m_Transform.rotation = glm::normalize(yawQuat * pitchQuat * rotation);
		}
		
		ViewWindow::OnRender();
	}
}
