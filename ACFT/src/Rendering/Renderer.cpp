module;

#include <mutex>

module Renderer;

import Types;
import Log;
import Config;
import Config.Thread;
import Event;
import ACFT.Thread;
import ACFT.Literals;
import ACFT.RenderingContexts;
import :OpenGLRenderer;

namespace ACFT
{
	Ref<Renderer>& Renderer::Init(Ref<Window> window)
	{
		std::lock_guard<std::mutex> lock(s_Mtx);

		static Ref<Renderer> null_renderer = nullptr;
		
		if (Config::CompileTime::IsRenderThreadUsed() && !ThreadFeatures::IsRenderThread())
		{
			ACFT_LOG_ERROR("Renderer can only be initialized in render thread!");
			return null_renderer;
		}

		if (s_Instance)
			return s_Instance;
		
		switch (Config::GetRenderAPI())
		{
		default:
			ACFT_LOG_ERROR("[Renderer] Trying to use an invalid Render API type!");
		case RenderAPI::OpenGL:
			s_Instance = MakeRef<OpenGLRenderer>();
			s_Instance->m_Window = window;
			break;
		}

		auto resize_callback = [&renderer = s_Instance](Ref<Event> event) -> void
			{
				if (event->GetType() == Events::WINDOW_RESIZE)
				{
					renderer->m_EventQueue.Push(event);
				}
			};
		EventManager::Global().Subscribe(s_Instance, Events::WINDOW_RESIZE, resize_callback);

		return s_Instance;
	}

	Ref<Renderer>& Renderer::Get()
	{
		std::lock_guard<std::mutex> lock(s_Mtx);

		if (!s_Instance)
		{
			ACFT_LOG_FATAL("[Renderer] Error occurred: Trying to get the renderer without initializing it.");
			exit(-1);
		}

		return s_Instance;
	}

	void Renderer::CleanRenderer()
	{
		// Shader identifiers belong to the renderer cache; drop ShaderLib's
		// handles before that cache is released (REN-05).
		ShaderLib::Cleanup();
		std::lock_guard<std::mutex> lock(s_Mtx);
		s_Instance.reset();
	}

	Ref<Window>& Renderer::GetWindow()
	{
		return Renderer::Get()->m_Window;
	}

	void Renderer::SetCamera(Ref<Camera> cam)
	{
		m_RenderContext.camera = cam;
	}

	void Renderer::SetShader(Ref<Shader> sha)
	{
		m_RenderContext.shader = sha;
	}
}
