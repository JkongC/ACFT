module;

#include <atomic>

#include "Platform.h"

export module Window;

import <unordered_map>;
import <functional>;
import Types;
import Layer;

namespace ACFT
{
	// ACFT application coordinates: one content-space coordinate system for an
	// application's window. Origin is the top-left of the content area, +x is
	// right and +y is down; one unit is one framebuffer pixel. It is not a
	// scene/world coordinate and does not follow the display content scale.
	export struct ApplicationPosition
	{
		double x = 0.0;
		double y = 0.0;
	};

	// Convert GLFW window coordinates (relative to the content area top-left)
	// into ACFT application coordinates. windowWidth/Height are the window size
	// in GLFW screen coordinates; framebufferWidth/Height are its pixels. The
	// display content scale is intentionally not an input. If the window has no
	// drawable area, the input is returned unchanged.
	export ACFT_API ApplicationPosition WindowPosToApplicationPos(
		double x, double y,
		int windowWidth, int windowHeight,
		int framebufferWidth, int framebufferHeight);

	export enum class CursorType
	{
		normal = 0, input, crosshair, pointing_hand, h_resize, v_resize, nwse_resize, nesw_resize, all_resize
	};

	export struct UserAreaRect
	{
		float left = 0.0f;
		float right = 0.0f;
		float top = 0.0f;
		float bottom = 0.0f;
		bool use_percentage = false;
	};

	export enum class WindowDrawArea
	{
		whole = 0, user
	};
	
	export class Window
	{
	public:
		static ACFT_API Ref<Window> InitWindow(int width, int height, bool customized_border = false, UserAreaRect user_area = {});
		
		// Current application-coordinate extent (framebuffer pixels).
		ACFT_API inline int GetWidth() const { return m_Width.load(std::memory_order_acquire); }

		ACFT_API inline int GetHeight() const { return m_Height.load(std::memory_order_acquire); }

		ACFT_API virtual std::pair<int, int> GetPos() = 0;
		ACFT_API virtual void SetPos(int x, int y) = 0;

		ACFT_API virtual bool BorderCustomized() const { return m_CustomizedBorder; }

		ACFT_API virtual bool ShouldClose() = 0;
		ACFT_API virtual void PollEvents() = 0;
		ACFT_API virtual void WaitEvents() = 0;

		ACFT_API virtual void SwapFrameBuffers() = 0;

		ACFT_API virtual void* GetRawWindow() = 0;

		ACFT_API virtual void MakeContextCurrent() = 0;
		ACFT_API virtual void DetachContext() = 0;

		ACFT_API virtual void SetCursor(CursorType cursor) = 0;
		// Switch between the visible cursor and a hidden, grabbed cursor with an
		// unbounded virtual position (GLFW_CURSOR_DISABLED). This is the pointer
		// capture mode. In capture mode, subtract successive application-coordinate
		// cursor positions to get a display-scale-independent relative delta.
		ACFT_API virtual void SetCursorCaptured(bool captured) = 0;
		ACFT_API virtual bool IsCursorCaptured() const = 0;
		ACFT_API virtual void SetDragAbility(bool allow_drag) = 0;

		// Set user area of the window. Requires the window to be border-customized.
		ACFT_API virtual void SetUserArea(UserAreaRect area);
		ACFT_API virtual const UserAreaRect& GetUserArea() const { return m_UserArea; }
		ACFT_API virtual std::pair<float, float> GetUserAreaSize();
		ACFT_API virtual bool IsPosInUserArea(double x, double y);

		ACFT_API std::pair<double, double> WindowPosToUserAreaPos(double x, double y);
		ACFT_API std::pair<double, double> UserAreaPosToWindowPos(double x, double y);

		ACFT_API virtual void Minimize() = 0;
		ACFT_API virtual void Maximize() = 0;

		ACFT_API virtual void MarkShouldClose() = 0;

		ACFT_API virtual void SetOpacity(float alpha) = 0;

	protected:
		Window(int width, int height, bool customized_border, UserAreaRect user_area) : m_Width(width), m_Height(height)
			, m_CustomizedBorder(customized_border), m_UserArea(user_area) {}

	protected:
		// Written by the render thread's WINDOW_RESIZE callback and read by the render
		// thread (renderer/camera) as well as potentially by other threads (e.g. the
		// main thread's camera conversion). Atomic so these cross-thread reads are not a
		// C++ data race (RUN-02).
		std::atomic<int> m_Width;
		std::atomic<int> m_Height;

		bool m_CustomizedBorder;
		UserAreaRect m_UserArea;
	};
}
