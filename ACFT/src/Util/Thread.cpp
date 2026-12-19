module ACFT.Thread;

import <atomic>;
import <functional>;
import <mutex>;
import <string_view>;
import <thread>;
import <utility>;

import Log;

namespace ACFT
{
	Thread::Thread(bool immediate_start, const std::function<void()>& thread_func)
		: m_Func(thread_func)
	{
		// m_Thread is created in the constructor body, after all members are constructed
		// (RUN-03). The worker captures only a copy of the callable, never `this`, so the
		// Thread object may later be removed/destroyed while the worker is running.
		if (immediate_start)
		{
			m_Thread = std::thread(m_Func);
			m_Id = m_Thread.get_id();
			m_Started = true;
			m_Func = nullptr;
		}
	}

	bool ThreadManager::IsThreadExisted(const std::string_view& thread_name)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);
		return ThreadManager::s_Threads.find(thread_name) != ThreadManager::s_Threads.end();
	}

	void ThreadManager::CreateThread(std::string_view thread_name, bool immediate_start, const std::function<void()>& thread_func)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

		auto& threads = ThreadManager::s_Threads;

		if (auto it = threads.find(thread_name);
			it == threads.end())
		{
			Thread* t = new Thread(immediate_start, thread_func);
			threads.emplace(thread_name, Scope<Thread>(t));
		}
		else
		{
			ACFT_LOG_WARN("Trying to create an existed thread \"{}\"!", thread_name);
		}
	}

	void ThreadManager::StartThread(std::string_view thread_name)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

		auto it = ThreadManager::s_Threads.find(thread_name);
		if (it == ThreadManager::s_Threads.end())
		{
			ACFT_LOG_WARN("Trying to start a non-existent thread \"{}\"!", thread_name);
			return;
		}

		Thread& t = *it->second;
		if (t.m_Started)
			return;

		// All manager bookkeeping (m_Func/m_Started/m_Thread/m_Id) happens under s_Mtx.
		// The OS thread is only created here for non-immediate threads; by now all
		// Thread members are fully constructed.
		t.m_Thread = std::thread(t.m_Func);
		t.m_Id = t.m_Thread.get_id();
		t.m_Started = true;
		t.m_Func = nullptr;
	}

	void ThreadManager::JoinThread(std::string_view thread_name)
	{
		Scope<Thread> thread;

		{
			std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

			auto it = ThreadManager::s_Threads.find(thread_name);
			if (it == ThreadManager::s_Threads.end())
			{
				ACFT_LOG_WARN("Trying to join a non-existent thread \"{}\"!", thread_name);
				return;
			}

			Thread* t = it->second.get();
			if (t == nullptr)
			{
				ThreadManager::s_Threads.erase(it);
				return;
			}

			if (!t->m_Started)
			{
				ACFT_LOG_WARN("Thread \"{}\" has not been started; call StartThread before JoinThread.", thread_name);
				return;
			}

			if (!t->m_Thread.joinable())
			{
				// A detached std::thread is not joinable; calling join() would throw.
				// There is no worker left to wait for, so drop the manager record.
				ACFT_LOG_WARN("Thread \"{}\" has already been detached and cannot be joined; removing its record.", thread_name);
				ThreadManager::s_Threads.erase(it);
				return;
			}

			if (t->m_Thread.get_id() == std::this_thread::get_id())
			{
				ACFT_LOG_WARN("Thread \"{}\" cannot join itself; call JoinThread from another thread.", thread_name);
				return;
			}

			// Take ownership out of the map, then join without holding the manager lock:
			// the worker may call back into ThreadManager while finishing, and holding
			// s_Mtx across std::thread::join() could deadlock (RUN-03).
			thread = std::move(it->second);
			ThreadManager::s_Threads.erase(it);
		}

		thread->m_Thread.join();
	}

	void ThreadManager::DetachThread(std::string_view thread_name)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

		auto it = ThreadManager::s_Threads.find(thread_name);
		if (it == ThreadManager::s_Threads.end())
		{
			ACFT_LOG_WARN("Trying to detach a non-existent thread \"{}\"!", thread_name);
			return;
		}

		Thread* t = it->second.get();
		if (t == nullptr)
			return;

		if (t->m_Detached.load(std::memory_order_acquire))
			return;

		if (!t->m_Started)
		{
			ACFT_LOG_WARN("Thread \"{}\" has not been started; call StartThread before DetachThread.", thread_name);
			return;
		}

		if (!t->m_Thread.joinable())
		{
			ACFT_LOG_WARN("Thread \"{}\" is not joinable and cannot be detached.", thread_name);
			return;
		}

		t->m_Thread.detach();

		// Keep the record in s_Threads so IsThreadDetached() and IsCurrentThread() can
		// still answer for the detached thread. RemoveThread() may drop it explicitly;
		// that is safe because the worker never references the Thread object.
		t->m_Detached.store(true, std::memory_order_release);
	}

	bool ThreadManager::IsCurrentThread(std::string_view thread_name)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

		if (auto it = ThreadManager::s_Threads.find(thread_name);
			it != ThreadManager::s_Threads.end())
		{
			return it->second->m_Id == std::this_thread::get_id();
		}

		return false;
	}

	bool ThreadManager::IsThreadDetached(std::string_view thread_name)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

		if (auto it = ThreadManager::s_Threads.find(thread_name);
			it != ThreadManager::s_Threads.end())
		{
			return it->second->m_Detached.load(std::memory_order_acquire);
		}

		return false;
	}

	void ThreadManager::RemoveThread(std::string_view thread_name)
	{
		std::lock_guard<std::recursive_mutex> lock(ThreadManager::s_Mtx);

		auto it = ThreadManager::s_Threads.find(thread_name);
		if (it == ThreadManager::s_Threads.end())
			return;

		Thread* t = it->second.get();
		if (t != nullptr && t->m_Thread.joinable())
		{
			// Destroying a joinable std::thread calls std::terminate. Refuse instead of
			// silently detaching/joining; the caller must JoinThread or DetachThread first.
			ACFT_LOG_WARN("Refusing to remove thread \"{}\" while it is joinable; join or detach it first.", thread_name);
			return;
		}

		ThreadManager::s_Threads.erase(it);
	}
}
