module;

#include <algorithm>
#include <cmath>
#include <numbers>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

module Camera;

import Renderer;

namespace ACFT
{
	namespace
	{
		struct OrthoViewportRect
		{
			float left = 0.0f;
			float bottom = 0.0f;
			float width = 0.0f;
			float height = 0.0f;
		};

		// Same pixel rectangle that OpenGLRenderer::SetWindowDrawArea(user) gives
		// glViewport: a customized-border window uses its user area, any other
		// window uses the whole client area.
		OrthoViewportRect GetOrthoViewportRect(Window& window)
		{
			const int window_width = window.GetWidth();
			const int window_height = window.GetHeight();

			if (!window.BorderCustomized())
				return { 0.0f, 0.0f, static_cast<float>(window_width), static_cast<float>(window_height) };

			const UserAreaRect& area = window.GetUserArea();
			int x = 0, y = 0, width = window_width, height = window_height;
			if (area.use_percentage)
			{
				x = static_cast<int>(window_width * area.left);
				y = static_cast<int>(window_height * area.bottom);
				width = static_cast<int>(window_width - window_width * area.right - x);
				height = static_cast<int>(window_height - window_height * area.top - y);
			}
			else
			{
				x = static_cast<int>(area.left);
				y = static_cast<int>(area.bottom);
				width = static_cast<int>(window_width - x - area.right);
				height = static_cast<int>(window_height - y - area.top);
			}

			return { static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height) };
		}
	}

	Camera::Camera(CameraType type)
		: m_Type(type)
	{
		// Cameras do not subscribe to events. The old automatic subscription went through
		// EnableRefFromThis/RefFromThis(), which is not usable for MakeRef-created objects
		// (MEM-04) and only registered an empty, never-valid key. Camera::OnEvent is a
		// no-op today, so removing the subscription changes no behaviour.
	}
	
	OrthographicCamera::OrthographicCamera()
		: Camera(CameraType::ortho), m_XPos(0.0f), m_YPos(0.0f)
	{
		
	}

	std::pair<float, float> OrthographicCamera::GetPos() const
	{
		return std::make_pair(m_XPos, m_YPos);
	}

	void OrthographicCamera::SetPos(float x, float y)
	{
		m_XPos = x;
		m_YPos = y;
	}

	void OrthographicCamera::AddPos(float x, float y)
	{
		m_XPos += x;
		m_YPos += y;
	}

	float OrthographicCamera::GetRotateAngle() const
	{
		return m_RotateAngle;
	}

	void OrthographicCamera::SetRotateAngle(float angle)
	{
		m_RotateAngle = angle;
	}

	void OrthographicCamera::AddRotateAngle(float angle)
	{
		m_RotateAngle += angle;
	}

	float OrthographicCamera::GetScale() const
	{
		return m_Scale;
	}

	void OrthographicCamera::SetScale(float scale)
	{
		m_Scale = scale;
	}

	void OrthographicCamera::MultiplyScale(float scale)
	{
		m_Scale *= scale;
	}

	glm::mat4 OrthographicCamera::GetVPMatrix(float viewport_width, float viewport_height) const
	{
		if (!(viewport_width > 0.0f) || !(viewport_height > 0.0f))
			return glm::mat4(1.0f);

		const float half_width = viewport_width * 0.5f;
		const float half_height = viewport_height * 0.5f;
		const glm::vec3 center(m_XPos + half_width, m_YPos + half_height, 0.0f);

		// Rotation and scale belong in the view transform (around the view centre),
		// not in clip space where a non-square viewport distorts rotation.
		glm::mat4 vp = glm::ortho(-half_width, half_width, -half_height, half_height, -1.0f, 1.0f);
		vp = glm::rotate(vp, m_RotateAngle, glm::vec3(0.0f, 0.0f, 1.0f));
		vp = glm::scale(vp, glm::vec3(m_Scale, m_Scale, 1.0f));
		vp = glm::translate(vp, -center);
		return vp;
	}

	std::pair<float, float> OrthographicCamera::WindowPosToWorldPos(Ref<Window>& window, float xpos, float ypos)
	{
		const OrthoViewportRect viewport = GetOrthoViewportRect(*window);
		const float center_x = m_XPos + viewport.width * 0.5f;
		const float center_y = m_YPos + viewport.height * 0.5f;

		// GLFW cursor positions are top-left based pixels; the view is y-up.
		const float dx = xpos - (viewport.left + viewport.width * 0.5f);
		const float dy = (static_cast<float>(window->GetHeight()) - ypos) - (viewport.bottom + viewport.height * 0.5f);

		// Inverse of GetVPMatrix's view transform: undo the rotation and the
		// scale about the view centre (R(-angle) * delta / scale).
		const float c = std::cos(m_RotateAngle);
		const float s = std::sin(m_RotateAngle);
		return {
			center_x + (c * dx + s * dy) / m_Scale,
			center_y + (-s * dx + c * dy) / m_Scale
		};
	}

	void OrthographicCamera::OnEvent(Ref<Event> event)
	{

	}

	PerspectiveCamera::PerspectiveCamera()
		: Camera(CameraType::perspective)
	{
	}

	void PerspectiveCamera::SetPos(glm::vec3 pos)
	{
		m_Pos = pos;
	}

	void PerspectiveCamera::SetFOV(float fov)
	{
		m_FOV = fov;
	}

	void PerspectiveCamera::SetYaw(float yaw)
	{
		m_Yaw = yaw;
	}

	void PerspectiveCamera::SetPitch(float pitch)
	{
		m_Pitch = pitch;
	}

	glm::mat4 PerspectiveCamera::GetVPMatrix(float viewport_width, float viewport_height) const
	{
		const float aspect = (viewport_width > 0.0f && viewport_height > 0.0f)
			? viewport_width / viewport_height
			: 1.0f;

		// Keep the up vector stable at the poles: the stored pitch is unchanged,
		// only the matrix uses a value strictly inside (-pi/2, pi/2).
		constexpr float pitch_limit = std::numbers::pi_v<float> / 2.0f - 0.0001f;
		const float pitch = std::clamp(m_Pitch, -pitch_limit, pitch_limit);
		const float cos_pitch = std::cos(pitch);
		const glm::vec3 forward(
			cos_pitch * std::sin(m_Yaw),
			std::sin(pitch),
			-cos_pitch * std::cos(m_Yaw));

		const glm::mat4 view = glm::lookAt(m_Pos, m_Pos + forward, glm::vec3(0.0f, 1.0f, 0.0f));
		return glm::perspective(m_FOV, aspect, 0.1f, 100.0f) * view;
	}

	void PerspectiveCamera::OnEvent(Ref<Event> event)
	{

	}
}
