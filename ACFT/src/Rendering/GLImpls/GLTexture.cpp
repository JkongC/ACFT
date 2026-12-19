module;

#include <glew.h>
#include <glfw3.h>

#include <utility>

module Renderer:GLTexture;

import Types;
import Atlas;
import Log;

#include "gldbg.h"

namespace GLImplementations
{
	using namespace ACFT;

	GLTexture::GLTexture(Ref<Atlas> atlas)
	{
		if (!atlas)
		{
			ACFT_LOG_ERROR("[GLTexture] Trying to create a texture from a null atlas!");
			return;
		}

		const unsigned char* data = atlas->GetInternalData();
		m_Width = atlas->GetTotalWidth();
		m_Height = atlas->GetTotalHeight();

		if (data == nullptr || m_Width <= 0 || m_Height <= 0)
		{
			ACFT_LOG_ERROR("[GLTexture] Atlas has no data; texture was not created!");
			m_Width = 0;
			m_Height = 0;
			return;
		}

		GLCall(glCreateTextures(GL_TEXTURE_2D, 1, &m_ID));

		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_MIN_FILTER, GL_NEAREST));
		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_MAG_FILTER, GL_NEAREST));
		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE));
		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE));

		GLCall(glTextureStorage2D(m_ID, 1, GL_RGBA8, m_Width, m_Height));
		GLCall(glTextureSubImage2D(
			m_ID, 0, 0, 0, m_Width, m_Height,
			GL_RGBA, GL_UNSIGNED_BYTE, data
		));
	}

	GLTexture::GLTexture(Ref<Image> img)
	{
		if (!img || img->GetInternalData() == nullptr || img->GetWidth() <= 0 || img->GetHeight() <= 0)
		{
			ACFT_LOG_ERROR("[GLTexture] Image is empty; texture was not created!");
			return;
		}

		if (img->GetChannels() != 4)
		{
			ACFT_LOG_ERROR("[GLTexture] Only 4-channel (RGBA) images are supported, got {} channels!", img->GetChannels());
			return;
		}

		const unsigned char* data = img->GetInternalData();
		GLCall(glCreateTextures(GL_TEXTURE_2D, 1, &m_ID));

		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_MIN_FILTER, GL_NEAREST));
		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_MAG_FILTER, GL_NEAREST));
		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE));
		GLCall(glTextureParameteri(m_ID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE));

		m_Width = img->GetWidth();
		m_Height = img->GetHeight();

		GLCall(glTextureStorage2D(m_ID, 1, GL_RGBA8, m_Width, m_Height));
		GLCall(glTextureSubImage2D(
			m_ID, 0, 0, 0, m_Width, m_Height,
			GL_RGBA, GL_UNSIGNED_BYTE, data
		));
	}

	GLTexture::GLTexture(GLTexture&& other) noexcept
		: m_Width(other.m_Width)
		, m_Height(other.m_Height)
		, m_ID(std::exchange(other.m_ID, 0))
	{
		other.m_Width = 0;
		other.m_Height = 0;
	}

	GLTexture& GLTexture::operator=(GLTexture&& other) noexcept
	{
		if (this != &other)
		{
			if (m_ID != 0)
			{
				GLCall(glDeleteTextures(1, &m_ID));
				m_ID = 0;
			}

			m_Width = other.m_Width;
			m_Height = other.m_Height;
			m_ID = std::exchange(other.m_ID, 0);
			other.m_Width = 0;
			other.m_Height = 0;
		}

		return *this;
	}

	GLTexture::~GLTexture()
	{
		if (m_ID != 0)
		{
			GLCall(glDeleteTextures(1, &m_ID));
			m_ID = 0;
		}
	}

	void GLTexture::Bind(unsigned int id)
	{
		GLCall(glBindTexture(GL_TEXTURE_2D, id));
	}

	void GLTexture::Unbind(unsigned int = 0)
	{
		GLCall(glBindTexture(GL_TEXTURE_2D, 0));
	}

	void GLTexture::Bind() const
	{
		GLCall(glBindTexture(GL_TEXTURE_2D, m_ID));
	}

	void GLTexture::Unbind() const
	{
		GLCall(glBindTexture(GL_TEXTURE_2D, 0));
	}
}
