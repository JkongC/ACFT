module;

#include <entt/entity/registry.hpp>

module Event;

import <mutex>;
import <utility>;
import <vector>;
import Log;

namespace ACFT
{
	EventType::EventType(entt::entity type)
		: m_Identifier(type), m_Name("")
	{ }

	EventType::~EventType()
	{
		EventRegistry::GetRegistry().destroy(m_Identifier);
	}

	bool EventType::IsSame(const Ref<EventType>& type)
	{
		return m_Identifier == type->m_Identifier;
	}

	EventTypeBuilder::EventTypeBuilder()
		: m_BuildFunc(nullptr), m_NameBuffer("")
	{ }

	EventTypeBuilder& EventTypeBuilder::Name(const std::string& name)
	{
		m_NameBuffer = name;
		return *this;
	}

	Event::Event(const Ref<EventType>& type)
		: m_Identifier(EventManager::m_AllEvents.create()), m_Type(type), m_Mutable(true)
	{ }

	Event::~Event()
	{
		EventManager::m_AllEvents.destroy(m_Identifier);
	}

	void Event::Const()
	{
		m_Mutable = false;
	}

	const Ref<EventType> EventRegistry::Register(const EventTypeBuilder& type_builder)
	{
		entt::entity type = s_Registry.create();
		type_builder.m_BuildFunc(type);
		EventType* t = new EventType(type);
		t->m_Name = std::move(type_builder.m_NameBuffer);
		return s_Types.emplace_back(t);
	}

	entt::registry& EventRegistry::GetRegistry()
	{
		return s_Registry;
	}

	bool EventRegistry::AssertTypeExists(const Ref<EventType>& type)
	{
		if (!type)
		{
			ACFT_LOG_WARN("Event type is null!");
			return false;
		}

		if (!s_Registry.valid(type->m_Identifier))
		{
			ACFT_LOG_WARN("Event type \"{}\" doesn't exist or is not registered!", type->GetName());
			return false;
		}
		
		return true;
	}

	const std::vector<Ref<EventType>>& EventRegistry::GetAllTypes()
	{
		return s_Types;
	}

	EventManager& EventManager::Global()
	{
		static EventManager global_manager;
		return global_manager;
	}

	void EventManager::QueueEvent(Ref<Event> event)
	{
		if (!event)
		{
			ACFT_LOG_WARN("[Event] Trying to queue a null event. Doing nothing instead.");
			return;
		}

		m_EventQueue.Push(event);
	}

	Ref<Event> EventManager::PollEvent()
	{
		return m_EventQueue.Pop().value_or(nullptr);
	}

	bool EventManager::PollEventAndDistribute()
	{
		if (auto event = m_EventQueue.Pop().value_or(nullptr))
		{
			DistributeEvent(event);
			return true;
		}
		return false;
	}

	std::size_t EventManager::PollAllEventsAndDistribute()
	{
		std::size_t dispatched = 0;
		while (PollEventAndDistribute())
			++dispatched;
		return dispatched;
	}

	std::size_t EventManager::GetQueuedEventCount() const
	{
		return m_EventQueue.GetSize();
	}

	void EventManager::DistributeEvent(Ref<Event> event)
	{
		if (!event)
		{
			ACFT_LOG_WARN("[Event] Trying to distribute a null event. Doing nothing instead.");
			return;
		}

		event->Const();
		
		if (!EventRegistry::AssertTypeExists(event->GetType()))
		{
			ACFT_LOG_WARN("Trying to distribute an event of an unregistered type!");
			return;
		}

		// Copy a snapshot of the subscriber list while holding the lock, then call
		// the callbacks without it. Callbacks may subscribe, unsubscribe or
		// distribute another event without deadlocking or invalidating iteration.
		std::vector<std::pair<View<void>, SubscriberFunc>> snapshot;
		{
			std::lock_guard<std::mutex> lock(m_Mtx);
			auto map_it = m_Subscribers.find(event->GetType());
			if (map_it == m_Subscribers.end())
				return;

			auto& map = map_it->second;
			for (auto it = map.begin(); it != map.end();)
			{
				if (it->first.expired())
				{
					it = map.erase(it);
				}
				else
				{
					snapshot.emplace_back(it->first, it->second);
					++it;
				}
			}
		}

		for (auto& [obj_view, callback] : snapshot)
		{
			// Keep the locked strong reference alive while the callback runs.
			if (auto sptr = obj_view.lock())
			{
				callback(event);
			}
		}
	}
}
