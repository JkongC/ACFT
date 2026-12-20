module;

#define STB_IMAGE_IMPLEMENTATION
#include <stbi/stb_image.h>

#include <Windows.h>
#include <malloc.h>

#include <utility>

module Image;

import Log;

namespace ACFT
{
	Image::Image()
	{
	}

	Image::Image(Image&& other) noexcept
		: m_Data(std::exchange(other.m_Data, nullptr))
		, m_ImagePath(std::move(other.m_ImagePath))
		, m_Width(std::exchange(other.m_Width, 0))
		, m_Height(std::exchange(other.m_Height, 0))
		, m_Channels(std::exchange(other.m_Channels, 0))
	{
		other.m_ImagePath.clear();
	}

	Image& Image::operator=(Image&& other) noexcept
	{
		if (this == &other)
			return *this;

		if (this->m_Data != nullptr)
			stbi_image_free(this->m_Data);

		this->m_Data = std::exchange(other.m_Data, nullptr);
		this->m_ImagePath = std::move(other.m_ImagePath);
		this->m_Width = std::exchange(other.m_Width, 0);
		this->m_Height = std::exchange(other.m_Height, 0);
		this->m_Channels = std::exchange(other.m_Channels, 0);
		other.m_ImagePath.clear();

		return *this;
	}
	
	Image::Image(const std::filesystem::path& path, bool flip_vertically)
	{
		InitImage(path, flip_vertically);
	}

	Image::~Image()
	{
		if (this->m_Data != nullptr)
			stbi_image_free(this->m_Data);
	}

	void Image::InitImage(const std::filesystem::path& path, bool flip_vertically)
	{
		if (m_Data)
		{
			ACFT_LOG_WARN("Trying to init an image that is already initialized.");
			return;
		}

		this->m_ImagePath = path;
		this->m_Width = 0;
		this->m_Height = 0;
		this->m_Channels = 0;
	
		int source_channels = 0;
		stbi_set_flip_vertically_on_load(flip_vertically ? 1 : 0);
		// The renderer stores/uploads textures as RGBA. Ask stb to normalize
		// grayscale/RGB sources to four channels on the normal load path.
		this->m_Data = stbi_load(path.string().c_str(), &this->m_Width, &this->m_Height, &source_channels, 4);

		if (this->m_Data == nullptr)
		{
			ACFT_LOG_WARN("Failed to load Image \"{}\"!", path.string());
			return;
		}

		this->m_Channels = 4;
		if (source_channels != 4)
		{
			ACFT_LOG_WARN("[Image] Image \"{}\" has {} source channel(s); converted to RGBA on load.", path.string(), source_channels);
		}
	}
}
