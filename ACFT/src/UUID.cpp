module;

#include <random>
#include <mutex>

module UUID;

static std::random_device random_device;
static std::mt19937_64 rd_engine(random_device());
static std::uniform_int_distribution<uint64_t> dist(0, UINT64_MAX);
static std::mutex uuid_mutex;

namespace ACFT
{
	UUID::UUID()
	{
		std::lock_guard<std::mutex> lock(uuid_mutex);
		do
		{
			pack.low = dist(rd_engine);
			pack.high = dist(rd_engine);
		} while (pack.low == 0 && pack.high == 0);
	}

	UUID::UUID(const UUID& other)
		: pack(other.pack)
	{ }

	UUID::UUID(UUID&& other) noexcept
		: pack(other.pack)
	{
		other.pack.low = 0;
		other.pack.high = 0;
	}

	bool UUID::operator==(const UUID& other) const
	{
		return (pack.low == other.pack.low) && (pack.high == other.pack.high);
	}

	bool UUID::operator!=(const UUID& other) const
	{
		return (pack.low != other.pack.low) || (pack.high != other.pack.high);
	}

	UUID& UUID::operator=(const UUID& other) noexcept
	{
		pack = other.pack;
		return *this;
	}

	UUID& UUID::operator=(UUID&& other) noexcept
	{
		if (this != &other)
		{
			pack = other.pack;
			other.pack.low = 0;
			other.pack.high = 0;
		}
		return *this;
	}

	UUID::operator bool() const noexcept
	{
		return (pack.low | pack.high) != 0;
	}
}
