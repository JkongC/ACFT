module;

#include "Platform.h"

export module Image;

export import <filesystem>;

namespace ACFT
{
	export class Image
	{
	public:
		ACFT_API Image();
		// Image owns the stb_image allocation through m_Data. Copying is not used
		// anywhere and the old copy constructor only re-read a path that was never
		// stored, so copies are rejected explicitly and moves transfer ownership.
		ACFT_API Image(const Image&) = delete;
		ACFT_API Image& operator=(const Image&) = delete;
		ACFT_API Image(Image&& other) noexcept;
		ACFT_API Image& operator=(Image&& other) noexcept;
		ACFT_API Image(const std::filesystem::path& path, bool flip_vertically = false);
		ACFT_API ~Image();

		ACFT_API void InitImage(const std::filesystem::path& path, bool flip_vertically = false);

		ACFT_API inline unsigned char* GetInternalData() { return this->m_Data; }
		ACFT_API inline int GetWidth() const { return this->m_Width; }
		ACFT_API inline int GetHeight() const { return this->m_Height; }
		ACFT_API inline int GetChannels() const { return this->m_Channels; }
		ACFT_API inline std::filesystem::path GetImagePath() const { return this->m_ImagePath; }

	private:
		unsigned char* m_Data = nullptr;
		std::filesystem::path m_ImagePath;

		int m_Width = 0;
		int m_Height = 0;
		int m_Channels = 0;
	};
}
