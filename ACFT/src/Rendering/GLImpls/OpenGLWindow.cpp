module;

#include <stbi/stb_image.h>

#include <glew.h>
#include <glfw3.h>

#if defined (ACFT_PLATFORM_WINDOWS)
#define GLFW_EXPOSE_NATIVE_WIN32
#include <glfw3native.h>
#include <Windows.h>
#include <dwmapi.h>
#pragma comment(lib, "Dwmapi.lib")
#endif

#include <entt/entity/registry.hpp>

#include <array>
#include <atomic>

module Window:OpenGLWindow;

import Log;
import Event;
import Config;

#include "gldbg.h"

namespace ACFT
{
	struct OpenGLWindow::WindowInfo
	{
		float ScaleX = 1.0f;
		float ScaleY = 1.0f;

		int DragStartX = 0;
		int DragStartY = 0;
		int WindowStartX = 0;
		int WindowStartY = 0;
		bool CanDrag = false;
		bool Dragging = false;

		// Standard cursors are cached per window and type. normal stays nullptr
		// (GLFW's default cursor); every other entry is created lazily and freed
		// before the GLFW window/GLFW itself is destroyed.
		std::array<GLFWcursor*, static_cast<size_t>(CursorType::all_resize) + 1> StandardCursors{};
		CursorType CurrentCursor = CursorType::normal;
		bool HasCursor = false;

#if defined (ACFT_PLATFORM_WINDOWS)
		HWND RawHandle;
#endif
	};
	
	std::atomic<size_t> WindowCount{ 0 };
	
	GLFWimage icon_img[1];
	
	OpenGLWindow::OpenGLWindow(int width, int height, bool customized_border, UserAreaRect user_area)
		: Window(width, height, customized_border, user_area), m_Info(new WindowInfo())
	{
		if (!glfwInit())
		{
			ACFT_LOG_FATAL("Failed to initialize glfw!");
			exit(-1);
		}

		glfwWindowHint(GLFW_DOUBLEBUFFER, GL_TRUE);
		glfwWindowHint(GLFW_AUTO_ICONIFY, GL_FALSE);
		glfwWindowHint(GLFW_FOCUS_ON_SHOW, GL_TRUE);
		glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
		glfwWindowHint(GLFW_VISIBLE, GL_FALSE);
		glfwWindowHint(GLFW_DECORATED, static_cast<int>(!customized_border));
		// GLTexture uses the OpenGL 4.5 direct-state-access entry points and the
		// built-in shaders are #version 420 core. Pin a matching compatibility
		// context instead of relying on the driver's default context.
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

		// Calculates where the window should be.
		GLFWmonitor* primary = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(primary);
		const int initial_width = m_Width.load(std::memory_order_acquire);
		const int initial_height = m_Height.load(std::memory_order_acquire);
		int pos_x = mode->width / 2 - initial_width / 2;
		int pos_y = mode->height / 2 - initial_height / 2;
		
		m_RawWindow = glfwCreateWindow(initial_width, initial_height, Config::GetWindowName().data(), nullptr, nullptr);
		if (!m_RawWindow)
		{
			glfwTerminate();
			ACFT_LOG_FATAL("Failed to initialize the window!");
			exit(-1);
		}

		// Adjust the window's location, then show it.
		glfwSetWindowPos(m_RawWindow, pos_x, pos_y);
		glfwShowWindow(m_RawWindow);
		int framebuffer_width = 0;
		int framebuffer_height = 0;
		glfwGetFramebufferSize(m_RawWindow, &framebuffer_width, &framebuffer_height);
		if (framebuffer_width > 0 && framebuffer_height > 0)
		{
			m_Width.store(framebuffer_width, std::memory_order_release);
			m_Height.store(framebuffer_height, std::memory_order_release);
		}

#if defined (ACFT_PLATFORM_WINDOWS)
		HWND handle = glfwGetWin32Window(m_RawWindow);
		m_Info->RawHandle = handle;
		if (customized_border)
		{
			DWM_WINDOW_CORNER_PREFERENCE corner = DWMWCP_ROUND;
			DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
			
			SetWindowPos(handle, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSIZE | SWP_NOCOPYBITS);
		}
#endif

		if (auto& icon = Config::GetWindowIcon();
			icon.GetInternalData() != nullptr)
		{
			icon_img[0].pixels = icon.GetInternalData();
			icon_img[0].width = icon.GetWidth();
			icon_img[0].height = icon.GetHeight();
			glfwSetWindowIcon(m_RawWindow, 1, icon_img);
		}

		glfwMakeContextCurrent(m_RawWindow);

		if (glewInit() != GLEW_OK)
		{
			ACFT_LOG_FATAL("Failed to initialize glew!");
			exit(-1);
		}

		ACFT_GL_LOG("OpenGL Version: {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));

		
		glfwSetCursorPosCallback(m_RawWindow, customized_border ? MousePosCallbackBorderless : MousePosCallback);
		glfwSetMouseButtonCallback(m_RawWindow, customized_border ? MouseButtonCallbackBorderless : MouseButtonCallback);
		glfwSetKeyCallback(m_RawWindow, KeyCallback);
		glfwSetScrollCallback(m_RawWindow, ScrollCallback);
		glfwSetFramebufferSizeCallback(m_RawWindow, WindowResizeCallback);

		glfwSetWindowUserPointer(m_RawWindow, m_Info);

		glfwGetWindowContentScale(m_RawWindow, &m_Info->ScaleX, &m_Info->ScaleY);

		WindowCount++;
	}

	OpenGLWindow::~OpenGLWindow()
	{
		if (m_Info)
		{
			for (GLFWcursor*& cursor : m_Info->StandardCursors)
			{
				if (cursor != nullptr)
				{
					glfwDestroyCursor(cursor);
					cursor = nullptr;
				}
			}
		}

		if (m_RawWindow)
		{
			glfwDestroyWindow(m_RawWindow);
			m_RawWindow = nullptr;
		}
		WindowCount--;

		if (m_Info)
			delete m_Info;

		if (WindowCount == 0)
			glfwTerminate();
	}

	std::pair<int, int> OpenGLWindow::GetPos()
	{
		std::pair<int, int> ret{};
		glfwGetWindowPos(m_RawWindow, &ret.first, &ret.second);
		return ret;
	}

	void OpenGLWindow::SetPos(int x, int y)
	{
		glfwSetWindowPos(m_RawWindow, x, y);
	}

	bool OpenGLWindow::ShouldClose()
	{
		return glfwWindowShouldClose(m_RawWindow);
	}

	void OpenGLWindow::PollEvents()
	{
		glfwPollEvents();
	}

	void OpenGLWindow::WaitEvents()
	{
		glfwWaitEvents();
	}

	void OpenGLWindow::Minimize()
	{
		glfwIconifyWindow(m_RawWindow);
	}

	void OpenGLWindow::Maximize()
	{
		glfwMaximizeWindow(m_RawWindow);
	}

	namespace
	{
		InputAction ToInputAction(int action)
		{
			switch (action)
			{
			case GLFW_PRESS: return InputAction::press;
			case GLFW_REPEAT: return InputAction::repeat;
			case GLFW_RELEASE: return InputAction::release;
			default: return InputAction::release;
			}
		}
		ApplicationPosition ToApplicationPosition(GLFWwindow* window, double x, double y)
		{
			int window_width = 0, window_height = 0;
			int framebuffer_width = 0, framebuffer_height = 0;
			glfwGetWindowSize(window, &window_width, &window_height);
			glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
			return WindowPosToApplicationPos(x, y,
				window_width, window_height, framebuffer_width, framebuffer_height);
		}
	}

	void OpenGLWindow::MousePosCallback(GLFWwindow* window, double xpos, double ypos)
	{
		const ApplicationPosition position = ToApplicationPosition(window, xpos, ypos);
		EventManager::Global().DistributeEvent(Events::MOUSE_POS,
			MousePosInfo{ position.x, position.y }
		);
	}
	
	void OpenGLWindow::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
	{
		const InputAction input_action = ToInputAction(action);
		EventManager::Global().DistributeEvent(Events::MOUSE_BUTTON,
			MouseButtonInfo{ button, input_action == InputAction::press, mods, input_action }
		);
	}

	void OpenGLWindow::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		const InputAction input_action = ToInputAction(action);
		EventManager::Global().DistributeEvent(Events::KEY,
			KeyInfo{ key, input_action == InputAction::press, scancode, mods, input_action }
		);
	}

	void OpenGLWindow::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
	{
		EventManager::Global().DistributeEvent(Events::SCROLL,
			ScrollInfo{ xoffset, yoffset }
		);
	}

	void OpenGLWindow::WindowResizeCallback(GLFWwindow* window, int width, int height)
	{
		EventManager::Global().DistributeEvent(Events::WINDOW_RESIZE,
			WindowSizeInfo{ width, height }
		);
	}

	void OpenGLWindow::MousePosCallbackBorderless(GLFWwindow* window, double xpos, double ypos)
	{	
#if defined (ACFT_PLATFORM_WINDOWS)
		WindowInfo& info = *static_cast<WindowInfo*>(glfwGetWindowUserPointer(window));
		
		if (info.Dragging)
		{
			POINT cursor_pos;
			GetCursorPos(&cursor_pos);
			int new_window_x = info.WindowStartX + (cursor_pos.x - info.DragStartX);
			int new_window_y = info.WindowStartY + (cursor_pos.y - info.DragStartY);
			SetWindowPos(info.RawHandle, nullptr, new_window_x, new_window_y, 0, 0, SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSIZE | SWP_NOCOPYBITS);
		}
#endif
		const ApplicationPosition position = ToApplicationPosition(window, xpos, ypos);
		EventManager::Global().DistributeEvent(Events::MOUSE_POS,
			MousePosInfo{ position.x, position.y }
		);
	}

	void OpenGLWindow::MouseButtonCallbackBorderless(GLFWwindow* window, int button, int action, int mods)
	{
		const InputAction input_action = ToInputAction(action);
		EventManager::Global().DistributeEvent(Events::MOUSE_BUTTON,
			MouseButtonInfo{ button, input_action == InputAction::press, mods, input_action }
		);
#if defined (ACFT_PLATFORM_WINDOWS)
		WindowInfo& info = *static_cast<WindowInfo*>(glfwGetWindowUserPointer(window));

		if (info.CanDrag && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		{
			POINT cursor_pos;
			GetCursorPos(&cursor_pos);
			RECT window_rect;
			GetWindowRect(info.RawHandle, &window_rect);
			info.DragStartX = cursor_pos.x;
			info.DragStartY = cursor_pos.y;
			info.WindowStartX = window_rect.left;
			info.WindowStartY = window_rect.top;
			info.Dragging = true;
		}
		else if (button == GLFW_MOUSE_BUTTON_LEFT && action != GLFW_PRESS)
		{
			info.Dragging = false;
		}
#endif
	}

	void OpenGLWindow::SwapFrameBuffers()
	{
		glfwSwapBuffers(m_RawWindow);
	}

	void* OpenGLWindow::GetRawWindow()
	{
		return m_RawWindow;
	}

	void OpenGLWindow::MakeContextCurrent()
	{
		glfwMakeContextCurrent(m_RawWindow);
	}

	void OpenGLWindow::DetachContext()
	{
		glfwMakeContextCurrent(nullptr);
	}

	void OpenGLWindow::SetCursor(CursorType cursor)
	{
		const size_t cursor_index = static_cast<size_t>(cursor);
		if (cursor_index >= m_Info->StandardCursors.size())
			return;

		if (m_Info->HasCursor && m_Info->CurrentCursor == cursor)
			return;

		GLFWcursor*& cached_cursor = m_Info->StandardCursors[cursor_index];
		if (cached_cursor == nullptr && cursor != CursorType::normal)
		{
			int shape = 0;
			switch (cursor)
			{
			case CursorType::input:          shape = GLFW_IBEAM_CURSOR; break;
			case CursorType::crosshair:      shape = GLFW_CROSSHAIR_CURSOR; break;
			case CursorType::pointing_hand:  shape = GLFW_POINTING_HAND_CURSOR; break;
			case CursorType::h_resize:       shape = GLFW_HRESIZE_CURSOR; break;
			case CursorType::v_resize:       shape = GLFW_VRESIZE_CURSOR; break;
			case CursorType::nwse_resize:    shape = GLFW_RESIZE_NWSE_CURSOR; break;
			case CursorType::nesw_resize:    shape = GLFW_RESIZE_NESW_CURSOR; break;
			case CursorType::all_resize:     shape = GLFW_RESIZE_ALL_CURSOR; break;
			default: break;
			}

			if (shape != 0)
				cached_cursor = glfwCreateStandardCursor(shape);
		}

		glfwSetCursor(m_RawWindow, cached_cursor);
		m_Info->CurrentCursor = cursor;
		m_Info->HasCursor = true;
	}

	void OpenGLWindow::SetDragAbility(bool allow_drag)
	{
		m_Info->CanDrag = allow_drag;
	}

	void OpenGLWindow::SetCursorCaptured(bool captured)
	{
		glfwSetInputMode(m_RawWindow, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
	}

	bool OpenGLWindow::IsCursorCaptured() const
	{
		return glfwGetInputMode(m_RawWindow, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
	}

	void OpenGLWindow::MarkShouldClose()
	{
		glfwSetWindowShouldClose(m_RawWindow, GLFW_TRUE);
	}

	void OpenGLWindow::SetOpacity(float alpha)
	{
		glfwSetWindowOpacity(m_RawWindow, alpha);
	}
}
