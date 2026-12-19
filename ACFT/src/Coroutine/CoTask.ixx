export module ACFT.CoTask;

import <coroutine>;
import <exception>;

namespace ACFT::Coroutine
{
	export template<typename T>
	struct TimestepTask;

	// Only the void form is kept: it is the coroutine used by the Sandbox
	// shutdown fade. See COR-01 and decision 2 in
	// docs/reviews/2026-12-19-decisions.md.
	template<>
	struct TimestepTask<void>
	{
		struct promise_type;
		using handle_type = std::coroutine_handle<promise_type>;

		struct promise_type
		{
			float time_step = 0.0f;

			TimestepTask<void> get_return_object() noexcept
			{
				return TimestepTask{ handle_type::from_promise(*this) };
			}
			std::suspend_always initial_suspend() noexcept { return {}; }
			std::suspend_always final_suspend() noexcept { return {}; }
			void return_void() noexcept {}
			void unhandled_exception() noexcept { std::terminate(); }
		};

		TimestepTask() noexcept = default;
		explicit TimestepTask(handle_type h) noexcept : handle(h) {}
		TimestepTask(const TimestepTask&) = delete;
		TimestepTask& operator=(const TimestepTask&) = delete;

		TimestepTask(TimestepTask&& other) noexcept : handle(other.handle)
		{
			other.handle = nullptr;
		}

		TimestepTask& operator=(TimestepTask&& other) noexcept
		{
			if (this != &other)
			{
				Destroy();
				handle = other.handle;
				other.handle = nullptr;
			}
			return *this;
		}

		~TimestepTask() { Destroy(); }

		// Resuming a finished (or empty) task is a no-op. A coroutine frame is
		// destroyed by the owner, exactly once, whether or not it completed.
		void operator()(float time_step)
		{
			if (!handle || handle.done())
				return;

			handle.promise().time_step = time_step;
			handle.resume();
		}

		// True while the coroutine can still be resumed.
		explicit operator bool() const noexcept
		{
			return handle && !handle.done();
		}

		bool Done() const noexcept
		{
			return !handle || handle.done();
		}

		struct TimestepAwaitable
		{
			promise_type* promise = nullptr;

			bool await_ready() const noexcept { return false; }
			void await_suspend(std::coroutine_handle<promise_type> h) noexcept
			{
				promise = &h.promise();
			}
			float await_resume() const noexcept
			{
				return promise->time_step;
			}
		};

	private:
		void Destroy() noexcept
		{
			if (handle)
			{
				handle.destroy();
				handle = nullptr;
			}
		}

	private:
		handle_type handle{};
	};
}
