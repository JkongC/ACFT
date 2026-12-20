module;

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

export module Camera;

import <utility>;

import Types;
import Event;
import Window;

namespace ACFT
{
	export enum class CameraType
	{
		ortho, perspective
	};
	
	export class Camera : public EnableRefFromThis<Camera>
	{
	public:
		CameraType GetType() const { return m_Type; }

		// viewport_width/height are the pixel size of the viewport the scene is
		// rendered into. The viewport origin is its lower-left corner.
		virtual glm::mat4 GetVPMatrix(float viewport_width, float viewport_height) const = 0;

		virtual void OnEvent(Ref<Event> event) = 0;

	protected:
		Camera(CameraType type);

	protected:
		CameraType m_Type;
	};
	
	export class OrthographicCamera : public Camera
	{
	public:
		OrthographicCamera();

		std::pair<float, float> GetPos() const;
		void SetPos(float x, float y);
		void AddPos(float x, float y);

		float GetRotateAngle() const;
		void SetRotateAngle(float angle);
		void AddRotateAngle(float angle);

		float GetScale() const;
		void SetScale(float scale);
		void MultiplyScale(float scale);

		// The view centre is Pos + viewport size / 2 in world units. At scale=1 and
		// angle=0, Pos is the lower-left corner of the visible world rectangle.
		// The angle is in radians (a positive angle rotates the scene CCW); scale
		// zooms about the centre and must not be zero.
		// Input must be ACFT application coordinates; the result is this camera's
		// own scene-world position for its Sandbox, not a framework-wide world space.
		std::pair<float, float> AppPosToWorldPos(Ref<Window>& window, float xpos, float ypos);

		virtual glm::mat4 GetVPMatrix(float viewport_width, float viewport_height) const override;

		virtual void OnEvent(Ref<Event> event) override;

	private:
		float m_XPos = 0.0f;
		float m_YPos = 0.0f;
		float m_RotateAngle = 0.0f;
		float m_Scale = 1.0f;
	};

	export class PerspectiveCamera : public Camera
	{
	public:
		PerspectiveCamera();

		glm::vec3 GetPos() const { return m_Pos; }
		void SetPos(glm::vec3 pos);

		float GetFOV() const { return m_FOV; }
		void SetFOV(float fov);

		float GetYaw() const { return m_Yaw; }
		void SetYaw(float yaw);

		float GetPitch() const{ return m_Pitch; }
		void SetPitch(float pitch);

		// Yaw/pitch/FOV are radians. Yaw=0/pitch=0 looks along -Z with +Y up; a
		// positive yaw turns towards +X and a positive pitch looks up. FOV is the
		// vertical field of view. Near/far remain fixed at 0.1/100.
		virtual glm::mat4 GetVPMatrix(float viewport_width, float viewport_height) const override;

		virtual void OnEvent(Ref<Event> event) override;

	private:
		glm::vec3 m_Pos = { 0.0f, 0.0f, 0.0f };
		float m_FOV = 1.0;
		float m_Yaw = 0.0f;
		float m_Pitch = 0.0f;
	};
}
