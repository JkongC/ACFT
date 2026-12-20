export module Timer;

import <chrono>;
import <functional>;
import <type_traits>;
import <utility>;

export namespace ACFT
{
	export using nanosecond = std::nano;
	export using millisecond = std::milli;
	export using second = std::ratio<1, 1>;

	template<typename period>
	concept RatioPeriod = requires
	{
		typename period::type;
		period::num;
		period::den;
	};

	template<typename type, typename period>
	concept Duration_Convertible = std::is_arithmetic_v<type> && RatioPeriod<period>;

	template<typename Type = float, typename Period = millisecond>
		requires Duration_Convertible<Type, Period>
	class NormalTimer
	{
	public:
		NormalTimer()
			: m_Last(std::chrono::steady_clock::now())
		{ }

		Type GetElapsed()
		{
			auto elapsed = std::chrono::steady_clock::now() - m_Last;
			return std::chrono::duration_cast<std::chrono::duration<Type, Period>>(elapsed).count();
		}

		void Flush()
		{
			m_Last = std::chrono::steady_clock::now();
		}

		Type GetElapsedAndFlush()
		{
			auto now = std::chrono::steady_clock::now();
			auto elapsed = std::chrono::duration_cast<std::chrono::duration<Type, Period>>(now - m_Last);
			m_Last = now;
			return elapsed.count();
		}

	private:
		std::chrono::time_point<std::chrono::steady_clock> m_Last;
	};

	// RUN-06: deterministic fixed-step accounting for the default main loop.
	// step and max_elapsed must be positive. One Advance() adds at most
	// max_elapsed so a long stall cannot trigger an unbounded catch-up.
	export class FixedStepAccumulator
	{
	public:
		FixedStepAccumulator(std::chrono::nanoseconds step, std::chrono::nanoseconds max_elapsed) noexcept
			: m_Step(step), m_MaxElapsed(max_elapsed)
		{ }
		
		int Advance(std::chrono::nanoseconds elapsed) noexcept
		{
			if (elapsed <= std::chrono::nanoseconds::zero())
				return 0;
			
			m_Accumulated += elapsed < m_MaxElapsed ? elapsed : m_MaxElapsed;
			
			int steps = 0;
			while (m_Accumulated >= m_Step)
			{
				m_Accumulated -= m_Step;
				++steps;
			}
			return steps;
		}
		
		std::chrono::nanoseconds GetStep() const noexcept { return m_Step; }
		std::chrono::nanoseconds GetAccumulated() const noexcept { return m_Accumulated; }
		std::chrono::nanoseconds GetTimeUntilNextStep() const noexcept { return m_Step - m_Accumulated; }
		
	private:
		std::chrono::nanoseconds m_Step;
		std::chrono::nanoseconds m_MaxElapsed;
		std::chrono::nanoseconds m_Accumulated{};
	};
	
	template<typename Type = float, typename Period = millisecond>
		requires Duration_Convertible<Type, Period>
	class ScopedTimer
	{
	public:
		ScopedTimer() = delete;

		ScopedTimer(std::function<void(Type)> callback)
			: m_Callback(std::move(callback))
		{
			this->m_Start = std::chrono::steady_clock::now();
		}

		~ScopedTimer()
		{
			if (m_Callback)
			{
				auto now = std::chrono::steady_clock::now();
				auto elapsed = std::chrono::duration_cast<std::chrono::duration<Type, Period>>(now - this->m_Start);
				this->m_Callback(elapsed.count());
			}
		}

	private:
		std::chrono::time_point<std::chrono::steady_clock> m_Start;
		std::function<void(Type)> m_Callback;
	};
}
