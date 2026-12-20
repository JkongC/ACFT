module;

#include <atomic>
#include <entt/entity/registry.hpp>

module Window;

import Types;
import Config;
import Event;
import Log;
import ACFT.Thread;
import ACFT.Literals;
import ACFT.RenderingContexts;
import :OpenGLWindow;

namespace ACFT
{
	ApplicationPosition WindowPosToApplicationPos(
		double x, double y,
		int windowWidth, int windowHeight,
		int framebufferWidth, int framebufferHeight)
	{
		if (windowWidth <= 0 || windowHeight <= 0 ||
			framebufferWidth <= 0 || framebufferHeight <= 0)
			return { x, y };
		return {
			x * static_cast<double>(framebufferWidth) / static_cast<double>(windowWidth),
			y * static_cast<double>(framebufferHeight) / static_cast<double>(windowHeight)
		};
	}

	Ref<Window> Window::InitWindow(int width, int height, bool customized_border, UserAreaRect user_area)
	{
		Ref<Window> window;

		switch (Config::GetRenderAPI())
		{
		case RenderAPI::OpenGL:
			window = MakeRef<OpenGLWindow>(width, height, customized_border, user_area);
			break;
		default:
			window = nullptr;
			break;
		}

		auto resize_callback = [wd = window.get()](Ref<Event> event) -> void
			{
				if (event->GetType() == Events::WINDOW_RESIZE)
				{
					if (auto* info = event->GetInfo<WindowSizeInfo>())
					{
						wd->m_Width.store(info->width, std::memory_order_release);
						wd->m_Height.store(info->height, std::memory_order_release);
					}
				}
			};
		EventManager::Global().Subscribe(window, Events::WINDOW_RESIZE, resize_callback);

		return window;
	}

	void Window::SetUserArea(UserAreaRect area)
	{
		if (m_CustomizedBorder)
		{
			m_UserArea = area;
		}
	}

	std::pair<float, float> Window::GetUserAreaSize()
	{
		const int width = m_Width.load(std::memory_order_acquire);
		const int height = m_Height.load(std::memory_order_acquire);

		if (m_UserArea.use_percentage)
		{
			return { width * (1.0f - m_UserArea.left - m_UserArea.right), height * (1.0f - m_UserArea.top - m_UserArea.bottom) };
		}
		else
		{
			return { width - m_UserArea.left - m_UserArea.right, height - m_UserArea.top - m_UserArea.bottom };
		}
	}

	bool Window::IsPosInUserArea(double x, double y)
	{
		const int width = m_Width.load(std::memory_order_acquire);
		const int height = m_Height.load(std::memory_order_acquire);

		double left, right, top, bottom;
		if (m_UserArea.use_percentage)
		{
			left = width * m_UserArea.left;
			right = width * (1.0f - m_UserArea.right);
			top = height * m_UserArea.top;
			bottom = height * (1.0f - m_UserArea.bottom);
		}
		else
		{
			left = m_UserArea.left;
			right = width - m_UserArea.right;
			top = m_UserArea.top;
			bottom = height - m_UserArea.bottom;
		}
		return x >= left && x <= right && y >= top && y <= bottom;
	}

	std::pair<double, double> Window::WindowPosToUserAreaPos(double x, double y)
	{
		const int width = m_Width.load(std::memory_order_acquire);
		const int height = m_Height.load(std::memory_order_acquire);

		double O_x, O_y;

		if (m_UserArea.use_percentage)
		{
			O_x = width * m_UserArea.left;
			O_y = height * m_UserArea.top;
		}
		else
		{
			O_x = m_UserArea.left;
			O_y = m_UserArea.top;
		}

		return { x - O_x, y - O_y };
	}

	std::pair<double, double> Window::UserAreaPosToWindowPos(double x, double y)
	{
		const int width = m_Width.load(std::memory_order_acquire);
		const int height = m_Height.load(std::memory_order_acquire);

		double O_x, O_y;

		if (m_UserArea.use_percentage)
		{
			O_x = width * m_UserArea.left;
			O_y = height * m_UserArea.top;
		}
		else
		{
			O_x = m_UserArea.left;
			O_y = m_UserArea.top;
		}

		return { x + O_x, y + O_y };
	}
}
