export module Memory;

export import <memory>;

import <atomic>;
import <compare>;
import <functional>;
import <utility>;

import TemplateHelper.Type;
using namespace TemplateHelper::Type;

template<size_t Size, size_t Align>
struct alignas(Align) _MemoryTraitBlock
{
	unsigned char padding[Size];
};

export template<typename T>
struct MemoryTrait
{
	using type = _MemoryTraitBlock<sizeof(T), alignof(T)>;
};

export template<typename T>
using MemoryTraitType = MemoryTrait<T>::type;

// An allocator manages a block of memory, including allocating it and releasing it.
export template<typename T>
concept Allocator = requires(T t, size_t n, std::decay_t<std::remove_reference_t<T>>::value_type * ptr)
{
	{ t.allocate(n) } -> std::convertible_to<typename std::decay_t<std::remove_reference_t<T>>::value_type*>;
	t.deallocate(ptr, n);
};

export template<Allocator Alloc>
struct AllocatorTraits
{
	using value_type = Alloc::value_type;

	static value_type* allocate(Alloc& allocator, size_t n)
	{
		return allocator.allocate(n);
	}

	static void deallocate(Alloc& allocator, value_type* ptr, size_t n)
	{
		allocator.deallocate(ptr, n);
	}
};

// A deleter ends an object's lifecycle, but don' necessarily release the memory.
// In other words, it's not operator delete's alias.
export template<typename T>
concept Deleter = requires(T t, std::decay_t<std::remove_reference_t<T>>::value_type * ptr)
{
	t(ptr);
};

export template<typename T>
struct DefaultAllocator
{
	using value_type = T;

	constexpr DefaultAllocator() = default;

	T* allocate(size_t n) const
	{
		return std::launder(
			reinterpret_cast<T*>(
				::operator new(sizeof(T), std::align_val_t{ alignof(T) })
				)
		);
	}

	void deallocate(T* ptr, size_t n) const
	{
		::operator delete(std::launder(ptr), std::align_val_t{ alignof(T) });
	}
};

export template<typename T>
constinit DefaultAllocator<T> default_allocator_v{};

export template<typename T>
struct DefaultDeleter
{
	using value_type = T;

	constexpr DefaultDeleter() = default;

	void operator()(value_type* ptr) const noexcept
	{
		if constexpr (!std::is_trivially_destructible_v<value_type>)
		{
			ptr->~T();
		}
	}
};

export template<typename T>
constinit DefaultDeleter<T> default_deleter_v{};

export template<typename T>
class Scope
{
public:
	using value_type = T;

	template<typename U>
	friend class Scope;

	template<typename U>
	friend class Ref;

	friend bool operator==(const Scope<T>& lhs, const Scope<T>& rhs) noexcept
	{
		return lhs.m_Obj == rhs.m_Obj;
	}

	friend std::strong_ordering operator<=>(const Scope<T>& lhs, const Scope<T>& rhs) noexcept
	{
		return lhs.m_Obj <=> rhs.m_Obj;
	}

	friend bool operator==(const Scope<T>& lhs, std::nullptr_t) noexcept
	{
		return lhs.m_Obj == nullptr;
	}

	friend std::strong_ordering operator<=>(const Scope<T>& lhs, std::nullptr_t) noexcept
	{
		// MSVC rejects the built-in `pointer <=> nullptr`; compare against a
		// typed null pointer instead (same ordering, valid built-in operator).
		return lhs.m_Obj <=> static_cast<T*>(nullptr);
	}

	Scope() noexcept : m_Obj(nullptr) {}
	explicit Scope(T* ptr) noexcept : m_Obj(ptr) {}
	Scope(std::nullptr_t) noexcept : m_Obj(nullptr) {}
	Scope(const Scope<T>&) = delete;
	Scope(Scope<T>&& other) noexcept
		: m_Obj(other.m_Obj)
	{
		other.m_Obj = nullptr;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	Scope(Scope<U>&& other) noexcept
		: m_Obj(static_cast<T*>(other.m_Obj))
	{
		other.m_Obj = nullptr;
	}

	Scope<T>& operator=(const Scope<T>&) = delete;
	Scope<T>& operator=(std::nullptr_t) noexcept
	{
		reset(nullptr);
		return *this;
	}

	Scope<T>& operator=(Scope<T>&& other) noexcept
	{
		if (this != &other)
			reset(other.release());

		return *this;
	}

	T* release() noexcept
	{
		T* ret = m_Obj;
		m_Obj = nullptr;
		return ret;
	}

	void reset(T* ptr) noexcept
	{
		// reset(get()) is treated as a no-op instead of freeing the object and
		// keeping a dangling pointer.
		if (ptr == m_Obj)
			return;

		FreeObj();
		m_Obj = ptr;
	}

	void swap(Scope<T>& other) noexcept
	{
		std::swap(m_Obj, other.m_Obj);
	}

	T* get() const noexcept
	{
		return m_Obj;
	}

	operator bool() const noexcept
	{
		return m_Obj != nullptr;
	}

	template<typename U = std::enable_if_t<!std::is_void_v<T>>>
	auto& operator*() const noexcept
	{
		return *m_Obj;
	}

	T* operator->() const noexcept
	{
		return m_Obj;
	}

	~Scope()
	{
		FreeObj();
	}

private:
	void FreeObj()
	{
		if (m_Obj != nullptr)
		{
			delete m_Obj;
			m_Obj = nullptr;
		}
	}

private:
	T* m_Obj;
};

template<typename T>
struct std::hash<Scope<T>>
{
	using is_transparent = int;

	size_t operator()(const Scope<T>& scope) const noexcept
	{
		return std::hash<typename Scope<T>::value_type*>{}(scope.get());
	}
};

export template<typename T, typename... Args>
Scope<T> MakeScope(Args&&... args)
{
	T* raw_ptr = new T(std::forward<Args>(args)...);
	return Scope<T>{raw_ptr};
}

struct _Ctrl_Base
{
	std::atomic<long> refs;
	std::atomic<long> weak_refs;

	// refs = number of owning Ref objects.
	// weak_refs = number of live View objects + 1 implicit token owned by the
	// strong references while refs > 0. The last Decref drops that token, so
	// the control block dies when both the object and every View are gone.
	_Ctrl_Base() noexcept : refs(1), weak_refs(1) {}
	virtual ~_Ctrl_Base() = default;

	_Ctrl_Base(const _Ctrl_Base&) = delete;
	_Ctrl_Base& operator=(const _Ctrl_Base&) = delete;

	virtual void DestroyObject() = 0;
	virtual void DeleteThis() = 0;

	void Incref() noexcept
	{
		refs.fetch_add(1, std::memory_order_relaxed);
	}

	// Atomically increments the strong count only while it is non-zero.
	// View::lock() uses this so that checking liveness and acquiring a strong
	// reference are a single operation; it can never resurrect an object whose
	// strong count has already reached zero.
	bool TryIncref() noexcept
	{
		long count = refs.load(std::memory_order_relaxed);
		while (count != 0)
		{
			if (refs.compare_exchange_weak(count, count + 1,
				std::memory_order_acq_rel, std::memory_order_relaxed))
			{
				return true;
			}
		}
		return false;
	}

	void Decref() noexcept
	{
		if (refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
		{
			DestroyObject();
			Decweak();
		}
	}

	void Incweak() noexcept
	{
		weak_refs.fetch_add(1, std::memory_order_relaxed);
	}

	void Decweak() noexcept
	{
		if (weak_refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
		{
			DeleteThis();
		}
	}
};

template<typename T>
struct _Ctrl_Small : public _Ctrl_Base
{
	T* obj;

	_Ctrl_Small(T* ptr) : obj(ptr) {}

	virtual void DestroyObject() override
	{
		delete obj;
	}

	virtual void DeleteThis() override
	{
		delete this;
	}
};

template<typename T, Allocator Alloc, Deleter Del = DefaultDeleter<T>>
struct _Ctrl : public _Ctrl_Base
{
	T* obj;
	Alloc* alloc;
	Del* del;

	_Ctrl(T* ptr, Alloc* allocator = nullptr, Del* deleter = nullptr)
		: obj(ptr), alloc(allocator), del(deleter)
	{
		if constexpr (std::is_same_v<Del, DefaultDeleter<T>>)
			del = &default_deleter_v<T>;
	}

	virtual void DestroyObject() override
	{
		if (del == nullptr)
		{
			delete obj;
		}
		else
		{
			(*del)(obj);
		}
	}

	virtual void DeleteThis() override
	{
		if (alloc == nullptr)
		{
			delete this;
		}
		else
		{
			// Read the allocator into a local before the block is released;
			// after deallocate this object no longer exists.
			Alloc* owning_alloc = alloc;
			alloc = nullptr;
			owning_alloc->deallocate(reinterpret_cast<Alloc::value_type*>(this), 1);
		}
	}
};

template<typename T, Allocator Alloc, Deleter Del = DefaultDeleter<T>>
	requires std::is_move_constructible_v<Alloc> || std::is_copy_constructible_v<Alloc>
struct _Ctrl_Owning_Allocator : public _Ctrl_Base
{
	T* obj;
	Alloc* alloc;
	Del* del;

	_Ctrl_Owning_Allocator(T* ptr) : obj(ptr), alloc(nullptr), del(nullptr)
	{
		if constexpr (std::is_same_v<Del, DefaultDeleter<T>>)
			del = &default_deleter_v<T>;
	}
	_Ctrl_Owning_Allocator(T* ptr, const Alloc& allocator, Del* deleter = nullptr) : obj(ptr), alloc(new Alloc(allocator)), del(deleter)
	{
		// Same rule as _Ctrl: the default deleter only ends the object's
		// lifetime. The object is constructed inline in the allocated block, so
		// `delete obj` here would be a delete of an interior pointer.
		if constexpr (std::is_same_v<Del, DefaultDeleter<T>>)
			del = &default_deleter_v<T>;
	}
	_Ctrl_Owning_Allocator(T* ptr, Alloc&& allocator, Del* deleter = nullptr) : obj(ptr), alloc(new Alloc(std::move(allocator))), del(deleter)
	{
		if constexpr (std::is_same_v<Del, DefaultDeleter<T>>)
			del = &default_deleter_v<T>;
	}

	virtual ~_Ctrl_Owning_Allocator() override
	{
		if (alloc != nullptr)
			delete alloc;
	}

	virtual void DestroyObject() override
	{
		if (del == nullptr)
		{
			delete obj;
		}
		else
		{
			(*del)(obj);
		}
	}

	virtual void DeleteThis() override
	{
		if (alloc != nullptr)
		{
			// The block contains this object; copy the allocator pointer out
			// before deallocate ends the block's lifetime.
			Alloc* owning_alloc = alloc;
			alloc = nullptr;
			owning_alloc->deallocate(reinterpret_cast<Alloc::value_type*>(this), 1);
			delete owning_alloc;
		}
		else
		{
			delete this;
		}
	}
};

template<typename T>
class View;

struct _CtrlMemoryTrait : public _Ctrl<int, DefaultAllocator<int>, DefaultDeleter<int>> {};

template<typename T>
using _RefInplaceBlockTypeTrait = Complex<_CtrlMemoryTrait, T>;

// Only makes sense when using AllocateMakeRef, which receives customized allocator.
export template<typename T>
struct RefInplaceBlockTraits
{
	using type = _RefInplaceBlockTypeTrait<T>;
	static constexpr size_t size = sizeof(type);
	static constexpr std::ptrdiff_t obj_offset = IndexedOffsetOf<type, 2>();
};

template<typename T>
class Ref;

template<typename T>
class EnableRefFromThis;

template<typename T>
concept _Can_Enable_Ref_From_This = requires { typename T::_Erft_Type; } && std::convertible_to<T*, typename T::_Erft_Type*>;

template<typename T>
inline constexpr bool _Can_Enable_Ref_From_This_v = _Can_Enable_Ref_From_This<T>;

export template<typename U, Allocator Alloc, typename... Args>
	requires std::is_same_v<typename std::decay_t<Alloc>::value_type, MemoryTraitType<typename RefInplaceBlockTraits<U>::type>>
inline Ref<U> AllocateMakeRef(Alloc&& allocator, Args&&... args) noexcept
{
	unsigned char* block = reinterpret_cast<unsigned char*>(allocator.allocate(1));
	U* obj_ptr = reinterpret_cast<U*>(block + RefInplaceBlockTraits<U>::obj_offset);

	_Ctrl_Base* block_ptr;
	if constexpr (std::is_lvalue_reference_v<Alloc>)
	{
		using Ctrl_Type = _Ctrl<U, std::decay_t<Alloc>, DefaultDeleter<U>>;
		block_ptr = std::construct_at(reinterpret_cast<Ctrl_Type*>(block), obj_ptr, &allocator);
	}
	else
	{
		using Ctrl_A_Type = _Ctrl_Owning_Allocator<U, std::decay_t<Alloc>, DefaultDeleter<U>>;
		block_ptr = std::construct_at(reinterpret_cast<Ctrl_A_Type*>(block), obj_ptr, std::forward<Alloc>(allocator));
	}

	Ref<U> ret{};
	ret.m_Ctrl = block_ptr;
	ret.m_Obj = obj_ptr;

	std::construct_at(obj_ptr, std::forward<Args>(args)...);

	// The base object must be fully constructed before m_View is written.
	// Writing it earlier was undefined behaviour, and EnableRefFromThis's own
	// default constructor would reset it anyway. RefFromThis()/ViewFromThis()
	// become usable once T's constructor has returned (not from inside it).
	if constexpr (_Can_Enable_Ref_From_This_v<U>)
	{
		static_cast<typename U::_Erft_Type*>(obj_ptr)->m_View = View<U>{ret};
	}
	
	return ret;
}

export template<typename U, Allocator Alloc, Deleter Del, typename... Args>
	requires std::is_same_v<typename std::decay_t<Alloc>::value_type, MemoryTraitType<typename RefInplaceBlockTraits<U>::type>>
inline Ref<U> AllocateMakeRef(Alloc&& allocator, Del& deleter, Args&&... args) noexcept
{
	using block_t = MemoryTraitType<typename RefInplaceBlockTraits<U>::type>;

	unsigned char* block = reinterpret_cast<unsigned char*>(allocator.allocate(1));
	U* obj_ptr = reinterpret_cast<U*>(block + RefInplaceBlockTraits<U>::obj_offset);

	_Ctrl_Base* block_ptr;
	if constexpr (std::is_lvalue_reference_v<Alloc>)
	{
		using Ctrl_Type = _Ctrl<U, std::decay_t<Alloc>, std::decay_t<Del>>;
		block_ptr = std::construct_at(reinterpret_cast<Ctrl_Type*>(block), obj_ptr, &allocator, &deleter);
	}
	else
	{
		using Ctrl_A_Type = _Ctrl_Owning_Allocator<U, std::decay_t<Alloc>, std::decay_t<Del>>;
		block_ptr = std::construct_at(reinterpret_cast<Ctrl_A_Type*>(block), obj_ptr, std::forward<Alloc>(allocator), &deleter);
	}

	Ref<U> ret{};
	ret.m_Ctrl = block_ptr;
	ret.m_Obj = obj_ptr;

	std::construct_at(obj_ptr, std::forward<Args>(args)...);

	// See the overload above: install the self-View only after construction.
	if constexpr (_Can_Enable_Ref_From_This_v<U>)
	{
		static_cast<typename U::_Erft_Type*>(obj_ptr)->m_View = View<U>{ ret };
	}

	return ret;
}

export template<typename U, typename... Args>
inline Ref<U> MakeRef(Args&&... args)
{
	using block_t = MemoryTraitType<typename RefInplaceBlockTraits<U>::type>;
	return AllocateMakeRef<U>(default_allocator_v<block_t>, std::forward<Args>(args)...);
}

export template<typename U, Deleter Del, typename... Args>
inline Ref<U> MakeRef(Del& deleter, Args&&... args)
{
	using block_t = MemoryTraitType<typename RefInplaceBlockTraits<U>::type>;
	return AllocateMakeRef<U>(default_allocator_v<block_t>, deleter, std::forward<Args>(args)...);
}

export template<typename T>
class Ref
{
public:
	using value_type = T;
	using view_type = View<value_type>;

	friend bool operator==(const Ref<T>& lhs, const Ref<T>& rhs) noexcept
	{
		return lhs.m_Obj == rhs.m_Obj;
	}

	friend std::strong_ordering operator<=>(const Ref<T>& lhs, const Ref<T>& rhs) noexcept
	{
		return lhs.m_Obj <=> rhs.m_Obj;
	}

	friend bool operator==(const Ref<T>& lhs, std::nullptr_t) noexcept
	{
		return lhs.m_Obj == nullptr;
	}

	friend std::strong_ordering operator<=>(const Ref<T>& lhs, std::nullptr_t) noexcept
	{
		// See Scope: compare with a typed null pointer, not nullptr directly.
		return lhs.m_Obj <=> static_cast<T*>(nullptr);
	}

	template<typename U>
	friend class View;

	template<typename U>
	friend class Ref;

	/**
	 * Use a allocator to manage memory allocation of the whole Ref.
	 *
	 * \param allocator An allocator that supports allocating a memory block that is suitable for the control block and the object.
	 * \param ...args Arguments used to contruct the object.
	 * \return The Ref made.
	 */
	template<typename U, Allocator Alloc, typename... Args>
		requires std::is_same_v<typename std::decay_t<Alloc>::value_type, MemoryTraitType<typename RefInplaceBlockTraits<U>::type>>
	friend Ref<U> AllocateMakeRef(Alloc&& allocator, Args&&... args) noexcept;

	template<typename U, Allocator Alloc, Deleter Del, typename... Args>
		requires std::is_same_v<typename std::decay_t<Alloc>::value_type, MemoryTraitType<typename RefInplaceBlockTraits<U>::type>>
	friend Ref<U> AllocateMakeRef(Alloc&& allocator, Del& deleter, Args&&... args) noexcept;

	template<typename U, typename... Args>
	friend Ref<U> MakeRef(Args&&... args);

	template<typename U, Deleter Del, typename... Args>
	friend Ref<U> MakeRef(Del& deleter, Args&&... args);

public:
	Ref() noexcept : m_Obj(nullptr), m_Ctrl(nullptr) {}
	Ref(std::nullptr_t) noexcept : m_Obj(nullptr), m_Ctrl(nullptr) {}

	// A null raw pointer produces an empty Ref: no control block is allocated
	// (so nothing can ever try to delete nullptr or hold a dead control block).
	explicit Ref(T* ptr) noexcept
		: m_Obj(nullptr), m_Ctrl(nullptr)
	{
		if (ptr != nullptr)
		{
			m_Ctrl = new _Ctrl_Small<T>(ptr);
			m_Obj = ptr;
		}
	}

	template<Deleter Del>
	explicit Ref(T* ptr, Del& deleter)
		: m_Obj(nullptr), m_Ctrl(nullptr)
	{
		if (ptr != nullptr)
		{
			m_Ctrl = new _Ctrl<T, DefaultAllocator<T>, Del>(ptr, nullptr, &deleter);
			m_Obj = ptr;
		}
	}

	Ref(const Ref<T>& other) noexcept
		: m_Obj(other.m_Obj), m_Ctrl(other.m_Ctrl)
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Incref();
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	Ref(const Ref<U>& other) noexcept
		: m_Obj(static_cast<T*>(other.m_Obj)), m_Ctrl(other.m_Ctrl)
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Incref();
	}

	Ref(Ref<T>&& other) noexcept
		: m_Obj(other.m_Obj), m_Ctrl(other.m_Ctrl)
	{
		other.m_Obj = nullptr;
		other.m_Ctrl = nullptr;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	Ref(Ref<U>&& other) noexcept
		: m_Obj(static_cast<T*>(other.m_Obj)), m_Ctrl(other.m_Ctrl)
	{
		other.m_Obj = nullptr;
		other.m_Ctrl = nullptr;
	}

	// Taking a strong reference from a View is an atomic "lock": if the strong
	// count has already reached zero (object destroyed, control block possibly
	// kept alive by other Views) the result is an empty Ref. The count is never
	// incremented from zero, so an expired View cannot resurrect its object.
	Ref(const View<T>& view) noexcept
		: m_Obj(nullptr), m_Ctrl(nullptr)
	{
		if (view.m_Ctrl != nullptr && view.m_Ctrl->TryIncref())
		{
			m_Obj = static_cast<T*>(view.m_Obj);
			m_Ctrl = view.m_Ctrl;
		}
	}

	Ref(Scope<T>&& scope)
		: Ref(scope.release())
	{ }

	Ref<T>& operator=(const Ref<T>& other) noexcept
	{
		if (this != &other)
		{
			// Take the new reference first; temp's destructor then releases the
			// old block. Self-assignment is a no-op and is safe even without
			// this branch (the copy would balance the later release).
			Ref<T> temp(other);
			swap(temp);
		}

		return *this;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	Ref<T>& operator=(const Ref<U>& other) noexcept
	{
		Ref<T> temp(other);
		swap(temp);
		return *this;
	}

	Ref<T>& operator=(Ref<T>&& other) noexcept
	{
		if (this != &other)
		{
			Ref<T> temp(std::move(other));
			swap(temp);
		}

		return *this;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	Ref<T>& operator=(Ref<U>&& other) noexcept
	{
		Ref<T> temp(std::move(other));
		swap(temp);
		return *this;
	}

	// Equivalent to assigning view.lock(): an expired View clears this Ref.
	Ref<T>& operator=(const View<T>& view) noexcept
	{
		Ref<T> temp(view);
		swap(temp);
		return *this;
	}

	Ref<T>& operator=(std::nullptr_t) noexcept
	{
		reset();
		return *this;
	}

	T* get() const noexcept
	{
		return m_Obj;
	}

	long use_count() const noexcept
	{
		return (m_Ctrl != nullptr) ? m_Ctrl->refs.load(std::memory_order_acquire) : 0;
	}

	template<typename U = std::enable_if_t<!std::is_void_v<T>>>
	auto& operator*() const noexcept
	{
		return *m_Obj;
	}

	T* operator->() const noexcept
	{
		return m_Obj;
	}

	void reset() noexcept
	{
		Ref<T> temp{};
		swap(temp);
	}

	// Replaces the owned object. nullptr releases the old object and leaves
	// this Ref empty; passing the pointer already owned by this Ref is a no-op.
	void reset(T* ptr) noexcept
	{
		if (ptr == m_Obj)
			return;

		Ref<T> temp(ptr);
		swap(temp);
	}

	void swap(Ref<T>& other) noexcept
	{
		std::swap(m_Obj, other.m_Obj);
		std::swap(m_Ctrl, other.m_Ctrl);
	}

	operator bool() const noexcept
	{
		return m_Obj != nullptr;
	}

	~Ref()
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Decref();
	}

private:
	T* m_Obj;
	_Ctrl_Base* m_Ctrl;
};

template<typename T>
struct std::hash<Ref<T>>
{
	using is_transparent = int;

	size_t operator()(const Ref<T>& ref) const noexcept
	{
		return std::hash<typename Ref<T>::value_type*>{}(ref.get());
	}
};

template<>
struct std::hash<Ref<void>>
{
	size_t operator()(const Ref<void>& ref) const noexcept
	{
		return std::hash<void*>{}(ref.get());
	}
};

export template<typename T>
class View
{
public:
	using value_type = T;

	template<typename U>
	friend class Ref;

	template<typename U>
	friend class View;

	friend bool operator==(const View<T>& lhs, const View<T>& rhs) noexcept
	{
		return lhs.m_Obj == rhs.m_Obj;
	}

	friend std::strong_ordering operator<=>(const View<T>& lhs, const View<T>& rhs) noexcept
	{
		return lhs.m_Obj <=> rhs.m_Obj;
	}

	friend bool operator==(const View<T>& lhs, std::nullptr_t) noexcept
	{
		return lhs.m_Obj == nullptr;
	}

	friend std::strong_ordering operator<=>(const View<T>& lhs, std::nullptr_t) noexcept
	{
		// See Scope: compare with a typed null pointer, not nullptr directly.
		return lhs.m_Obj <=> static_cast<void*>(nullptr);
	}

	View() noexcept
		: m_Ctrl(nullptr), m_Obj(nullptr)
	{ }

	View(std::nullptr_t) noexcept
		: m_Ctrl(nullptr), m_Obj(nullptr)
	{ }

	// A View never owns the object; creating or copying one only increments the
	// weak count. The control block stays alive until every View is gone, even
	// after the object itself has been destroyed (refs == 0).
	template<typename U>
		requires std::convertible_to<U*, T*>
	View(const Ref<U>& ref) noexcept
		: m_Ctrl(ref.m_Ctrl), m_Obj(static_cast<void*>(ref.m_Obj))
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Incweak();
	}

	View(const View<T>& other) noexcept
		: m_Ctrl(other.m_Ctrl), m_Obj(other.m_Obj)
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Incweak();
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	View(const View<U>& other) noexcept
		: m_Ctrl(other.m_Ctrl), m_Obj(other.m_Obj)
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Incweak();
	}

	View(View<T>&& other) noexcept
		: m_Ctrl(other.m_Ctrl), m_Obj(other.m_Obj)
	{
		other.m_Ctrl = nullptr;
		other.m_Obj = nullptr;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	View(View<U>&& other) noexcept
		: m_Ctrl(other.m_Ctrl), m_Obj(other.m_Obj)
	{
		other.m_Ctrl = nullptr;
		other.m_Obj = nullptr;
	}

	// Assignments acquire the new weak reference before releasing the old one
	// (copy-and-swap), so self-assignment and aliasing the same control block
	// are safe.
	View<T>& operator=(const View<T>& other) noexcept
	{
		if (this != &other)
		{
			View<T> temp(other);
			swap(temp);
		}

		return *this;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	View<T>& operator=(const View<U>& other) noexcept
	{
		View<T> temp(other);
		swap(temp);
		return *this;
	}

	View<T>& operator=(View<T>&& other) noexcept
	{
		if (this != &other)
		{
			View<T> temp(std::move(other));
			swap(temp);
		}

		return *this;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	View<T>& operator=(View<U>&& other) noexcept
	{
		View<T> temp(std::move(other));
		swap(temp);
		return *this;
	}

	View<T>& operator=(const Ref<value_type>& ref) noexcept
	{
		View<T> temp(ref);
		swap(temp);
		return *this;
	}

	template<typename U>
		requires std::convertible_to<U*, T*>
	View<T>& operator=(const Ref<U>& ref) noexcept
	{
		View<T> temp(ref);
		swap(temp);
		return *this;
	}

	View<T>& operator=(std::nullptr_t) noexcept
	{
		reset();
		return *this;
	}

	void reset() noexcept
	{
		if (m_Ctrl != nullptr)
		{
			// Clear first: Decweak may delete the control block.
			_Ctrl_Base* ctrl = m_Ctrl;
			m_Ctrl = nullptr;
			m_Obj = nullptr;
			ctrl->Decweak();
		}
	}

	void swap(View<T>& other) noexcept
	{
		std::swap(m_Obj, other.m_Obj);
		std::swap(m_Ctrl, other.m_Ctrl);
	}

	T* get() const noexcept
	{
		return static_cast<T*>(m_Obj);
	}

	long use_count() const noexcept
	{
		if (m_Obj == nullptr || m_Ctrl == nullptr)
			return 0;
		else
			return m_Ctrl->refs.load(std::memory_order_acquire);
	}

	bool expired() const noexcept
	{
		return use_count() == 0;
	}

	// Thread-safe lock: liveness check and strong increment are one atomic
	// compare-exchange loop in the control block (see _Ctrl_Base::TryIncref).
	// If the last strong reference is dropped concurrently, the result is an
	// empty Ref. It never increments a zero count and never revives the object.
	Ref<value_type> lock() const noexcept
	{
		return Ref<value_type>{*this};
	}

	~View()
	{
		if (m_Ctrl != nullptr)
			m_Ctrl->Decweak();
	}

private:
	_Ctrl_Base* m_Ctrl;
	void* m_Obj;
};

template<typename T>
struct std::hash<View<T>>
{
	size_t operator()(const View<T>& view) const noexcept
	{
		return std::hash<typename View<T>::value_type*>{}(view.get());
	}
};

template<>
struct std::hash<View<void>>
{
	size_t operator()(const View<void>& view) const noexcept
	{
		return std::hash<void*>{}(view.get());
	}
};

export template<typename T>
View<T> MakeView(const Ref<T>& ref) noexcept
{
	return View<T>{ref};
}

// This gives T the ability to get a Ref from its own. T must be constructed through MakeRef or AllocateMakeRef.
export template<typename T>
class EnableRefFromThis
{
public:
	using _Erft_Type = EnableRefFromThis<T>;

	EnableRefFromThis(const EnableRefFromThis<T>& other)
		: m_View(other.m_View)
	{ }

	EnableRefFromThis<T>& operator=(const EnableRefFromThis<T>& other) noexcept
	{
		m_View = other.m_View;
		return *this;
	}

protected:
	Ref<T> RefFromThis() const
	{
		// Safe lock: empty if the object is already gone or not installed yet.
		return Ref<T>{m_View};
	}

	View<T> ViewFromThis() const
	{
		return View<T>{m_View};
	}

	EnableRefFromThis() = default;

private:
	template<typename U, Allocator Alloc, typename... Args>
		requires std::is_same_v<typename std::decay_t<Alloc>::value_type, MemoryTraitType<typename RefInplaceBlockTraits<U>::type>>
	friend Ref<U> AllocateMakeRef(Alloc&& allocator, Args&&... args) noexcept;

	template<typename U, Allocator Alloc, Deleter Del, typename... Args>
		requires std::is_same_v<typename std::decay_t<Alloc>::value_type, MemoryTraitType<typename RefInplaceBlockTraits<U>::type>>
	friend Ref<U> AllocateMakeRef(Alloc&& allocator, Del& deleter, Args&&... args) noexcept;

	template<typename U, typename... Args>
	friend Ref<U> MakeRef(Args&&... args);

	template<typename U, Deleter Del, typename... Args>
	friend Ref<U> MakeRef(Del& deleter, Args&&... args);

private:
	View<T> m_View;
};
