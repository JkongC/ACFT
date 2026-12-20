module;

#include "Platform.h"

export module UUID;

import <cstdint>;
import <functional>;
import <string_view>;

namespace ACFT
{
	// Process-local random identifier: not RFC 4122 and not cryptographic.
	export class ACFT_API UUID
	{
	public:
		UUID();
		UUID(const UUID&);
		UUID(UUID&&) noexcept;

		bool operator==(const UUID& other) const;
		bool operator!=(const UUID& other) const;

		UUID& operator=(const UUID& other) noexcept;
		UUID& operator=(UUID&& other) noexcept;

		// False for the moved-from state; every constructed UUID is non-zero.
		operator bool() const noexcept;

	private:
		friend struct std::hash<UUID>;
		struct
		{
			uint64_t low;
			uint64_t high;
		} pack;
	};
}

namespace std
{
	template<>
	struct hash<ACFT::UUID>
	{
		size_t operator()(const ACFT::UUID& uuid) const
		{
			std::string_view v{reinterpret_cast<const char*>(&uuid.pack), sizeof(uuid.pack)};
			return std::hash<std::string_view>()(v);
		}
	};
}
