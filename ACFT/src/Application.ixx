module;

#include <functional>
#include <atomic>
#include <type_traits>
#include <utility>

#include "Platform.h"

export module Application;

import Renderer;
import Window;
import Event;

namespace ACFT
{
	// Base class of user-defined application.
	export class Application
	{
	public:
		template<typename T, typename... Args>
			requires std::is_base_of_v<Application, T>
		static Ref<Application> Create(Args&&... args)
		{
			Ref<Application> app = MakeRef<T>(std::forward<Args>(args)...);

			// The subscription key is a weak View<Application> owned by EventManager. The
			// callback itself must not own the application, or Engine::s_App.reset() could
			// never destroy it (RUN-01). EventManager::DistributeEvent invokes a callback
			// only while View::lock() succeeds, so this raw pointer stays valid for the
			// duration of OnEvent; once the application is destroyed the weak key is
			// expired and its entry is removed without calling the callback again.
			Application* app_ptr = app.get();
			auto& event_manager = EventManager::Global();
			auto event_callback = [app_ptr](Ref<Event> event) -> void { app_ptr->OnEvent(event); };
			for (auto& type : EventRegistry::GetAllTypes())
			{
				event_manager.Subscribe(app, type, event_callback);
			}

			s_AppCreated.store(true, std::memory_order_release);
			return app;
		}

		ACFT_API static bool AppExisted() { return s_AppCreated.load(std::memory_order_acquire); }

		ACFT_API virtual void Init() = 0;

		ACFT_API virtual void OnEvent(Ref<Event> event) = 0;
		ACFT_API virtual void OnUpdate(float time_step) = 0;
		ACFT_API virtual void OnRender() = 0;

		virtual ~Application()
		{
			s_AppCreated.store(false, std::memory_order_release);
		}

	private:
		static inline std::atomic<bool> s_AppCreated = false;
	};
}
