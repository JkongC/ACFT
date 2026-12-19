module Sprite;

import <vector>;

import Types;
import Image;
import Renderer;
import Log;

namespace ACFT
{
	void Sprite::UseAtlas(Ref<Atlas> atlas)
	{
		if (!atlas)
		{
			ACFT_LOG_ERROR("[Sprite] Trying to use a null atlas!");
			return;
		}

		// Replacing the atlas must not append to the previous frames or keep the
		// old animation progress.
		m_Textures.clear();
		m_CurrentIdx = 0;
		m_Timer = 0.0f;
		m_ImgCount = 0;

		const int texture_count = atlas->GetTextureCount();
		if (texture_count <= 0)
		{
			ACFT_LOG_WARN("[Sprite] Atlas has no textures; sprite has no frames.");
			return;
		}

		RenderObjectIdentifier id = Renderer::Get()->MakeTexture(atlas);

		m_Textures.reserve(static_cast<size_t>(texture_count));
		for (int i = 0; i < texture_count; i++)
		{
			m_Textures.push_back({ atlas->GetTextureInfo(i), id });
		}

		m_ImgCount = texture_count;
	}

	void Sprite::SetInterval(float interval_ms)
	{
		m_IntervalMs = interval_ms;
	}

	void Sprite::AccumulateTime(float time_step)
	{
		// A non-positive interval (or an empty sprite) used to make the loop below
		// spin forever. Treat it as "no animation" and drop stale accumulated time.
		if (m_IntervalMs <= 0.0f || m_ImgCount <= 0)
		{
			m_Timer = 0.0f;
			return;
		}

		m_Timer += time_step;
		while (m_Timer >= m_IntervalMs)
		{
			m_Timer -= m_IntervalMs;
			m_CurrentIdx = (m_CurrentIdx + 1) % m_ImgCount;
		}

		if (m_CurrentIdx >= m_ImgCount)
			m_CurrentIdx = 0;
	}

	const Texture& Sprite::GetCurrentImage() const
	{
		if (m_Textures.empty())
		{
			// Return a stable empty texture instead of throwing from std::vector::at.
			static const Texture empty{};
			return empty;
		}

		if (m_CurrentIdx < 0 || static_cast<size_t>(m_CurrentIdx) >= m_Textures.size())
			m_CurrentIdx = 0;

		return m_Textures.at(static_cast<size_t>(m_CurrentIdx));
	}
}
