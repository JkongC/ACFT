export module ACFT.Thread;

import <thread>;
import <functional>;
import <unordered_map>;
import <string>;
import <string_view>;
import <mutex>;
import <atomic>;

import Types;

namespace ACFT
{
	class ThreadManager;

	export class Thread
	{
	public:
		~Thread() = default;
		Thread(Thread&&) = default;

	private:
		friend class ThreadManager;
		
		Thread(bool immediate_start, const std::function<void()>& thread_func);

	private:
		// All state below is only touched by ThreadManager under ThreadManager::s_Mtx
		// (or by the constructor before the Thread is published into s_Threads).
		// The worker thread never captures/dereferences this Thread object: it only
		// owns a copy of m_Func. That makes removing/destroying a detached or
		// not-yet-started Thread record safe.
		std::function<void()> m_Func;
		bool m_Started = false;
		std::atomic<bool> m_Detached = false;
		std::thread::id m_Id{};
		std::thread m_Thread;
	};

	export class ThreadManager
	{
	public:
		static void CreateThread(std::string_view thread_name, bool immediate_start, const std::function<void()>& thread_func);
		static bool IsThreadExisted(const std::string_view& thread_name);
		static void StartThread(std::string_view thread_name);
		static void JoinThread(std::string_view thread_name);
		static void DetachThread(std::string_view thread_name);

		static bool IsCurrentThread(std::string_view thread_name);
		static bool IsThreadDetached(std::string_view thread_name);

		static void RemoveThread(std::string_view thread_name);


	private:
		ThreadManager() = default;
		ThreadManager(const ThreadManager&) = delete;
		ThreadManager& operator=(const ThreadManager&) = delete;

	private:
		static inline std::unordered_map<std::string, Scope<Thread>, StringHashFunc, EqualFunc> s_Threads;
		static inline std::recursive_mutex s_Mtx;
	};
}
