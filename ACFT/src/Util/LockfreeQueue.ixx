export module LockfreeQueue;

import <atomic>;
import <optional>;
import <utility>;
import Types;

namespace ACFT
{
	export template<typename T>
	struct AtomicRefNode
	{
		Ref<T> item;
		std::atomic<AtomicRefNode<T>*> next;

		AtomicRefNode()
			: item(nullptr), next(nullptr)
		{
		}

		AtomicRefNode(const Ref<T>& _item)
			: item(_item), next(nullptr)
		{
		}
	};

	export enum class QueueRejectStrategy
	{
		dispose_all, dispose_head
	};

	// Ref<T> FIFO whose Push/Pop must be serialized by the caller. Pop retires
	// the old head immediately; this implementation has no hazard-pointer or
	// epoch reclamation, so it is not safe for concurrent producers/consumers.
	// The supported build uses it only from the render-thread event domain.
	// A concurrent queue needs a separate reclamation design (MEM-07).
	export template<typename T, QueueRejectStrategy Str = QueueRejectStrategy::dispose_all, size_t MaxSize = 0>
	class LockfreeQueue
	{
		using InnerNodeType = AtomicRefNode<T>;
		using PtrType = Ref<T>;

	public:
		LockfreeQueue()
		{
			InnerNodeType* dummy = new InnerNodeType();
			head.store(dummy);
			tail.store(dummy);
		}

		~LockfreeQueue()
		{
			while (InnerNodeType* old_head = head.load())
			{
				head.store(old_head->next.load());
				delete old_head;
			}
		}

		size_t GetSize() const
		{
			return m_Size.load();
		}

		size_t GetMaxSize() const
		{
			return MaxSize;
		}

		void Push(const PtrType& item)
		{
			if (MaxSize != 0 && m_Size >= MaxSize)
			{
				if constexpr (Str == QueueRejectStrategy::dispose_all)
					return;
				else if constexpr (Str == QueueRejectStrategy::dispose_head)
					Pop();
			}

			InnerNodeType* new_node = new InnerNodeType(std::move(item));
			InnerNodeType* old_tail = nullptr;
			InnerNodeType* old_next = nullptr;

			while (true)
			{
				old_tail = tail.load();
				old_next = old_tail->next.load();

				if (old_tail == tail.load())
				{
					if (old_next == nullptr)
					{
						if (old_tail->next.compare_exchange_weak(old_next, new_node))
						{
							tail.compare_exchange_weak(old_tail, new_node);
							m_Size++;
							return;
						}
					}
					else
					{
						tail.compare_exchange_weak(old_tail, old_next);
					}
				}
			}
		}

		std::optional<PtrType> Pop()
		{
			InnerNodeType* old_head = nullptr;
			InnerNodeType* old_tail = nullptr;
			InnerNodeType* next = nullptr;

			while (true)
			{
				old_head = head.load();
				old_tail = tail.load();
				next = old_head->next.load();

				if (old_head == head.load())
				{
					if (old_head == old_tail)
					{
						if (next == nullptr)
							return std::nullopt;

						tail.compare_exchange_weak(old_tail, next);
					}
					else
					{
						PtrType& result = next->item;
						if (head.compare_exchange_weak(old_head, next))
						{
							delete old_head;
							m_Size--;
							return std::move(result);
						}
					}
				}
			}
		}

	private:
		std::atomic<InnerNodeType*> head;
		std::atomic<InnerNodeType*> tail;
		std::atomic<size_t> m_Size{ 0 };
	};
}
