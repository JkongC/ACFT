export module EventInfo;

namespace ACFT
{
	export enum class InputAction : int
	{
		release = 0,
		press = 1,
		repeat = 2
	};

	export struct MousePosInfo
	{
		// ACFT application coordinates (top-left origin, y down, framebuffer pixels).
		// When the cursor is captured this is the unbounded virtual cursor position.
		double x;
		double y;

		bool operator!=(const MousePosInfo&) const = default;
	};

	export struct MouseButtonInfo
	{
		int keycode; // GLFW mouse-button code (not the Keys enum).
		bool pressed;
		int mods;
		InputAction action{ InputAction::release };

		bool operator!=(const MouseButtonInfo&) const = default;
	};

	export struct KeyInfo
	{
		int keycode; // GLFW key code (not the Keys enum).
		bool pressed;
		int scancode;
		int mods;
		InputAction action{ InputAction::release };

		bool operator!=(const KeyInfo&) const = default;
	};

	export struct WindowSizeInfo
	{
		int width;
		int height;

		bool operator!=(const WindowSizeInfo&) const = default;
	};

	export struct ScrollInfo
	{
		double xoffset;
		double yoffset;

		bool operator!=(const ScrollInfo&) const = default;
	};
}
