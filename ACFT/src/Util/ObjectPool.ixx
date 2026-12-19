export module ACFT.ObjectPool;

import <atomic>;
import <cstdint>;
import <mutex>;
import <new>;
import <type_traits>;
import <unordered_set>;
import <vector>;

import Memory;
import Log;

namespace ACFT
{
	export enum class ObjectPoolMode
	{
		single_threaded, multi_threaded
	};

	// Fixed-capacity single-object allocator for the Event reference pool.
	// Only allocate(1) is supported. Pool slots are recognized by integer
	// address range, and overflow blocks are recorded so deallocate can tell
	// them apart from unrelated pointers without comparing unrelated pointers.
	export template<typename T, ObjectPoolMode mode = ObjectPoolMode::single_threaded>
	class ObjectPool
	{
	public:
		using value_type = std::decay_t<T>;
		using flags_type = std::vector<unsigned char>;

		static constexpr size_t DefaultCapacity = 1000;

		ObjectPool()
			: m_MemoryPool(DefaultCapacity)
			, m_OccupyFlag(DefaultCapacity, 0)
		{ }

		ObjectPool(size_t capacity)
			: m_MemoryPool(capacity)
			, m_OccupyFlag(capacity, 0)
		{ }

		value_type* allocate(size_t n)
		{
			if (n == 0)
				return nullptr;
			if (n > 1)
				throw std::bad_alloc();

			if constexpr (mode == ObjectPoolMode::multi_threaded)
			{
				for (size_t i = 0; i < m_OccupyFlag.size(); ++i)
				{
					std::atomic_ref<unsigned char> flag(m_OccupyFlag[i]);
					unsigned char expected = 0;
					if (flag.compare_exchange_strong(expected, 1,
							std::memory_order_acq_rel,
							std::memory_order_acquire))
					{
						return m_MemoryPool.start + i;
					}
				}
			}
			else
			{
				for (size_t i = 0; i < m_OccupyFlag.size(); ++i)
				{
					if (m_OccupyFlag[i] == 0)
					{
						m_OccupyFlag[i] = 1;
						return m_MemoryPool.start + i;
					}
				}
			}

			value_type* ptr = static_cast<value_type*>(
				::operator new(sizeof(value_type), std::align_val_t{ alignof(value_type) }));
			try
			{
				std::lock_guard<std::mutex> lock(m_FallbackMutex);
				m_Fallbacks.insert(ptr);
			}
			catch (...)
			{
				::operator delete(ptr, std::align_val_t{ alignof(value_type) });
				throw;
			}
			return ptr;
		}

		void deallocate(value_type* ptr, size_t n)
		{
			if (n == 0)
				return;
			if (n > 1)
				throw std::bad_alloc{};
			if (ptr == nullptr)
				return;

			const auto [in_pool, idx] = IsInPool(ptr);
			if (in_pool)
			{
				if constexpr (mode == ObjectPoolMode::multi_threaded)
				{
					std::atomic_ref<unsigned char> flag(m_OccupyFlag[idx]);
					if (flag.exchange(0, std::memory_order_acq_rel) == 0)
					{
						ACFT_LOG_WARN("[ObjectPool] Double deallocate of a pool slot was ignored.");
					}
				}
				else
				{
					if (m_OccupyFlag[idx] == 0)
					{
						ACFT_LOG_WARN("[ObjectPool] Double deallocate of a pool slot was ignored.");
						return;
					}
					m_OccupyFlag[idx] = 0;
				}
				return;
			}

			bool found = false;
			{
				std::lock_guard<std::mutex> lock(m_FallbackMutex);
				auto it = m_Fallbacks.find(ptr);
				if (it != m_Fallbacks.end())
				{
					m_Fallbacks.erase(it);
					found = true;
				}
			}
			if (found)
			{
				::operator delete(ptr, std::align_val_t{ alignof(value_type) });
				return;
			}

			ACFT_LOG_WARN("[ObjectPool] Deallocate ignored: pointer was not allocated by this pool.");
		}

		template<typename U>
		struct rebind
		{
			using other = std::allocator<U>;
		};

	private:
		struct Chunk
		{
			value_type* start;
			size_t capacity;

			Chunk(size_t capacity)
				: start(
					static_cast<value_type*>(::operator new(capacity * sizeof(value_type), std::align_val_t{ alignof(value_type) }))
				)
				, capacity(capacity)
			{ }

			Chunk(const Chunk&) = delete;

			Chunk(Chunk&& chunk) noexcept
				: start(chunk.start), capacity(chunk.capacity)
			{
				chunk.start = nullptr;
				chunk.capacity = 0;
			}

			~Chunk()
			{
				if (start != nullptr)
					::operator delete(static_cast<void*>(start), std::align_val_t{ alignof(value_type) });

				start = nullptr;
				capacity = 0;
			}
		};

		std::pair<bool, size_t> IsInPool(value_type* ptr) const noexcept
		{
			if (ptr == nullptr || m_MemoryPool.start == nullptr)
				return { false, 0 };

			const auto address = reinterpret_cast<std::uintptr_t>(ptr);
			const auto begin = reinterpret_cast<std::uintptr_t>(m_MemoryPool.start);
			const auto bytes = m_MemoryPool.capacity * sizeof(value_type);
			if (address < begin || address - begin >= bytes)
				return { false, 0 };

			const auto offset = address - begin;
			if (offset % sizeof(value_type) != 0)
				return { false, 0 };

			return { true, static_cast<size_t>(offset / sizeof(value_type)) };
		}

	private:
		Chunk m_MemoryPool;
		flags_type m_OccupyFlag;
		std::mutex m_FallbackMutex;
		std::unordered_set<value_type*> m_Fallbacks;
	};

	export template<typename T, ObjectPoolMode mode = ObjectPoolMode::single_threaded>
	using RefObjectPool = ObjectPool<MemoryTraitType<typename RefInplaceBlockTraits<T>::type>, mode>;
}
