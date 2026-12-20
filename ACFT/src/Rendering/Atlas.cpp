module Atlas;

import <utility>;
import Log;
import Image;

namespace ACFT
{
	Atlas::Atlas(int horizontal_textures, int vertical_textures)
		: m_MaxHorizontalTextures(horizontal_textures), m_MaxVerticalTextures(vertical_textures)
	{ }

	Atlas::~Atlas()
	{
		delete[] m_AtlasData;
		m_AtlasData = nullptr;
	}

	void Atlas::InitAtlas(int channels)
	{
		if (m_AtlasData != nullptr || m_Channels != 0)
		{
			ACFT_LOG_WARN("[Atlas] Trying to re-initialize an atlas that is already initialized.");
			return;
		}

		if (channels <= 0 || m_WidthPerTexture <= 0 || m_HeightPerTexture <= 0
			|| m_MaxHorizontalTextures <= 0 || m_MaxVerticalTextures <= 0)
		{
			ACFT_LOG_ERROR("[Atlas] Invalid atlas dimensions or channel count; atlas was not initialized.");
			return;
		}

		const size_t pixel_count = static_cast<size_t>(m_MaxHorizontalTextures)
			* static_cast<size_t>(m_WidthPerTexture)
			* static_cast<size_t>(m_MaxVerticalTextures)
			* static_cast<size_t>(m_HeightPerTexture);

		this->m_AtlasData = new unsigned char[pixel_count * static_cast<size_t>(channels)];
		this->m_Channels = channels;
	}

	TextureInfo Atlas::AddTexture(Image&& img)
	{
		return AddTexture(img);
	}
	
	TextureInfo Atlas::AddTexture(Image& img)
	{
		if (img.GetInternalData() == nullptr || img.GetWidth() <= 0 || img.GetHeight() <= 0 || img.GetChannels() <= 0)
		{
			ACFT_LOG_ERROR("[Atlas] Cannot add an empty or failed image to the atlas!");
			return {};
		}

		// GLTexture uploads the atlas as GL_RGBA8 / GL_RGBA. Keep the current
		// RGBA-only asset constraint explicit instead of reading past the data.
		if (img.GetChannels() != 4)
		{
			ACFT_LOG_ERROR("[Atlas] Only 4-channel (RGBA) images are supported, got {} channels!", img.GetChannels());
			return {};
		}

		if (m_MaxHorizontalTextures <= 0 || m_MaxVerticalTextures <= 0)
		{
			ACFT_LOG_ERROR("[Atlas] Invalid atlas grid size!");
			return {};
		}

		if (m_WidthPerTexture == 0)
			m_WidthPerTexture = img.GetWidth();
		if (m_HeightPerTexture == 0)
			m_HeightPerTexture = img.GetHeight();

		else if (img.GetWidth() != m_WidthPerTexture || img.GetHeight() != m_HeightPerTexture)
		{
			ACFT_LOG_ERROR("Inconsistent width/height in atlas is currently not supported!");
			return {};
		}

		if (m_Channels == 0)
		{
			InitAtlas(img.GetChannels());
			if (m_AtlasData == nullptr)
			{
				ACFT_LOG_ERROR("[Atlas] Failed to allocate atlas storage!");
				return {};
			}
		}
		else if (m_Channels != img.GetChannels())
		{
			ACFT_LOG_ERROR("Inconsistent channels in atlas is currently not supported!");
			return {};
		}

		if (m_CurrentRow >= m_MaxVerticalTextures || m_CurrentColumn >= m_MaxHorizontalTextures)
		{
			ACFT_LOG_ERROR("Trying to add a texture into a full atlas!");
			return {};
		}

		const unsigned char* img_data = img.GetInternalData();
		size_t atl_col_offset = static_cast<size_t>(m_CurrentColumn) * m_WidthPerTexture * m_Channels;
		size_t atl_per_row_offset = static_cast<size_t>(m_MaxHorizontalTextures) * m_WidthPerTexture * m_Channels;
		for (size_t row = 0; row < img.GetHeight(); row++)
		{
			size_t atl_row_offset = atl_per_row_offset * (m_HeightPerTexture * m_CurrentRow + row);
			memcpy(&this->m_AtlasData[atl_row_offset + atl_col_offset], &img_data[static_cast<size_t>(img.GetWidth()) * m_Channels * row], static_cast<size_t>(img.GetWidth()) * m_Channels);
		}
		
		TextureInfo info{};
		info.uv_coords.min_u = static_cast<float>(m_CurrentColumn) / static_cast<float>(m_MaxHorizontalTextures);
		// Data is copied in row order and uploaded without a flip, so atlas row 0
		// occupies the low-V band (the first image row goes to the texture bottom).
		info.uv_coords.min_v = static_cast<float>(m_CurrentRow) / m_MaxVerticalTextures;
		info.uv_coords.max_u = static_cast<float>(m_CurrentColumn + 1) / static_cast<float>(m_MaxHorizontalTextures);
		info.uv_coords.max_v = static_cast<float>(m_CurrentRow + 1) / m_MaxVerticalTextures;
		info.width = img.GetWidth();
		info.height = img.GetHeight();

		if (m_CurrentColumn == m_MaxHorizontalTextures - 1)
		{
			m_CurrentRow++;
			m_CurrentColumn = 0;
		}
		else m_CurrentColumn++;

		m_TempInfos.push_back(info);
		m_CurrentImgCount++;

		return info;
	}

	int Atlas::GetTextureCount()
	{
		return m_CurrentImgCount;
	}

	const TextureInfo& Atlas::GetTextureInfo(int idx)
	{
		static TextureInfo empty{};
		
		if (idx < 0 || static_cast<size_t>(idx) >= m_TempInfos.size())
		{
			ACFT_LOG_WARN("[Atlas] Index exceeded while trying to get TextureInfo. Returning empty info.");
			return empty;
		}

		return m_TempInfos.at(static_cast<size_t>(idx));
	}

	const unsigned char* Atlas::GetInternalData()
	{
		return m_AtlasData;
	}

	int Atlas::GetTextureWidth()
	{
		return m_WidthPerTexture;
	}

	int Atlas::GetTextureHeight()
	{
		return m_HeightPerTexture;
	}

	int Atlas::GetTotalWidth()
	{
		return m_WidthPerTexture * m_MaxHorizontalTextures;
	}

	int Atlas::GetTotalHeight()
	{
		return m_HeightPerTexture * m_MaxVerticalTextures;
	}
}
