module;

#include <semaphore>
#include <atomic>
#include <chrono>
#include <thread>

#include <glew.h>
#include <glfw3.h>

module ACFT;

import Types;
import Log;
import Application;
import Config.Thread;
import Atlas;
import Renderer;
import Timer;
import ACFT.Literals;
import ACFT.RenderingContexts;
import ACFT.Thread;

#include "Rendering/GLImpls/gldbg.h"

#define MTOp(x) if constexpr (fThreads != 0) x

namespace ACFT
{
	constexpr int fThreads = Config::CompileTime::GetFunctionalThreadCount();
	
	std::binary_semaphore windowReady{ 0 };
	std::counting_semaphore<fThreads> appReady{ 0 };
	std::binary_semaphore rendererContextCleaned{ 0 };
	std::binary_semaphore windowCleaned{ 0 };
	// Written by the main thread when its update loop ends, read by the render thread
	// as its loop condition. release/acquire makes the main thread's last App access
	// happen-before the render thread's teardown (ReleaseApp/ReleaseRenderer).
	std::atomic<bool> running = true;

	template<ptrdiff_t SignalCount>
	void AnnounceStage(std::counting_semaphore<SignalCount>& stage)
	{
		MTOp(stage.release(SignalCount));
	}

	template<ptrdiff_t SignalCount>
	void WaitStage(std::counting_semaphore<SignalCount>& stage)
	{
		MTOp(stage.acquire());
	}

	void Engine::ReleaseRenderer()
	{
		Renderer::CleanRenderer();
	}

	void Engine::ReleaseWindow()
	{
		Engine::s_Window.reset();
	}

	void Engine::ReleaseApp()
	{
		Engine::s_App.reset();
	}
	
	void Engine::InitWindow()
	{
		auto [width, height] = Config::GetWindowSize();
		Engine::s_Window = Window::InitWindow(width, height, false, Config::GetWindowUserArea());

		AnnounceStage(windowReady);
	}
	
	void Engine::InitWindowAndDetachContext()
	{
		auto [width, height] = Config::GetWindowSize();
		Engine::s_Window = Window::InitWindow(width, height, false, Config::GetWindowUserArea());
		Engine::s_Window->DetachContext();

		AnnounceStage(windowReady);
	}

	void Engine::InitRendererContext()
	{
		WaitStage(windowReady);

		Engine::s_Window->MakeContextCurrent();
		Renderer::Init(Engine::s_Window);
		ShaderLib::Init();
	}

	void Engine::InitApp()
	{
		Engine::s_App->Init();

		AnnounceStage(appReady);
	}

	void Engine::CleanRendererContext()
	{
		Engine::ReleaseApp();
		Engine::ReleaseRenderer();

		AnnounceStage(rendererContextCleaned);
	}

	void Engine::CleanWindow()
	{
		WaitStage(rendererContextCleaned);

		Engine::ReleaseWindow();

		AnnounceStage(windowCleaned);
	}
	
// ------------------------------------------------------------------------
// Engine running logic.

	void Engine::EventThreadFunc()
	{
		InitWindowAndDetachContext();

		WaitStage(appReady);

		auto& window = Engine::s_Window;
		while (!window->ShouldClose())
		{
			window->WaitEvents();
		}

		running.store(false, std::memory_order_release);

		Engine::CleanWindow();
	}
	
	void Engine::RenderThreadFunc()
	{
		ThreadFeatures::SetRenderThread();
		
		if constexpr (!Config::CompileTime::IsEventThreadUsed())
			Engine::InitWindow();
			
		Engine::InitRendererContext();
		Engine::InitApp();

		auto& app = Engine::s_App;
		while (running.load(std::memory_order_acquire))
		{
			app->OnRender();

			if (Config::IsFPSProfilerUsed())
				FPSProfiler::RecordFrame();

			if constexpr (!Config::CompileTime::IsEventThreadUsed())
				s_Window->PollEvents();
		}

		Engine::CleanRendererContext();
	}
	
	// Only the default Windows + MSVC Render-only configuration (ACFT_RENDER_THREAD
	// defined, ACFT_EVENT_THREAD not defined) is supported and verified in this pass.
	// Other thread combinations in this file are frozen (RUN-04 / decision 3).
	//
	// Visibility/lifetime handshake for the default path:
	//  * windowReady:  render thread publishes s_Window; render thread itself acquires it
	//                  in InitRendererContext. appReady: main thread acquires it before
	//                  touching App.
	//  * `running` (atomic release/acquire): main thread stops touching App before it
	//                  stores false; the render thread acquires false and then resets App
	//                  and Renderer. Main joins the render thread, so the render thread has
	//                  fully returned before Window is released.
	//  * rendererContextCleaned: render thread announces App + Renderer are released;
	//                  CleanWindow still waits on it before releasing Window.
	// GLFW calls from the main thread (ShouldClose / MarkShouldClose) are the accepted
	// RUN-05 architecture debt; this pass does not move window/events off the render thread.
	int Engine::Start(int argc, char** argv)
	{
		using namespace Config::CompileTime;
		
		Logger::Init();
		Config::LockConfig();

		auto& app = Engine::s_App;

		if constexpr (IsEventThreadUsed())
		{
			ThreadManager::CreateThread(Threads::EVENT, true, Engine::EventThreadFunc);
			ThreadManager::DetachThread(Threads::EVENT);

			if constexpr (!IsRenderThreadUsed())
			{
				Engine::InitRendererContext();
			}
		}

		if constexpr (IsRenderThreadUsed())
		{		
			ThreadManager::CreateThread(Threads::RENDER, true, Engine::RenderThreadFunc);
			if constexpr (IsEventThreadUsed())
			{
				// Non-default Event+Render configuration: frozen, keep the old detach path.
				ThreadManager::DetachThread(Threads::RENDER);
			}
			// Default Render-only path: keep RENDER joinable and call JoinThread after
			// the main loop, so the render thread has fully returned before main resets
			// Window and the process exits.
		}

		if constexpr (!IsEventThreadUsed() && !IsRenderThreadUsed())
		{
			Engine::InitWindow();
			Engine::InitRendererContext();
			Engine::InitApp();
		}

		WaitStage(appReady);

		auto& window = Engine::s_Window;
		NormalTimer timer;

		if (IsEventThreadUsed())
		{
			while (running)
			{
				app->OnUpdate(timer.GetElapsedAndFlush());

				if constexpr (!IsRenderThreadUsed())
				{
					app->OnRender();
				}
			}
		}
		else
		{
			while (!window->ShouldClose())
			{
				app->OnUpdate(timer.GetElapsedAndFlush());

				if constexpr (!IsRenderThreadUsed())
				{
					app->OnRender();
				}
				else
				{
					// VSync only throttles the render thread, so this loop would otherwise
					// spin at full speed (RUN-06). A short sleep lowers CPU use without
					// adding a wake-up handshake: exit is still observed via ShouldClose
					// and the atomic `running` flag.
					std::this_thread::sleep_for(std::chrono::milliseconds(1));
				}
			}

			running.store(false, std::memory_order_release);
		}
		
		if constexpr (!IsRenderThreadUsed())
		{
			Engine::CleanRendererContext();
		}

		if constexpr (IsEventThreadUsed())
		{
			WaitStage(windowCleaned);
		}
		else
		{
			if constexpr (IsRenderThreadUsed())
			{
				// Join before releasing Window: the render thread signals
				// rendererContextCleaned only after ReleaseApp + ReleaseRenderer, and
				// joining additionally waits for its function to return.
				ThreadManager::JoinThread(Threads::RENDER);
			}
			Engine::CleanWindow();
		}
		
		return 0;
	}
}
