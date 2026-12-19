module;

#include <glew.h>
#include <glfw3.h>

#include <utility>

module Renderer:GLIndexBuffer;

import Log;

#include "gldbg.h"

namespace GLImplementations
{
	using namespace ACFT;

	IndexBuffer::IndexBuffer()
	{
		GLCall(glGenBuffers(1, &m_BufferID));
	}

	IndexBuffer::IndexBuffer(IndexBuffer&& other) noexcept
		: m_BufferID(std::exchange(other.m_BufferID, 0))
		, m_Count(other.m_Count)
		, m_Size(other.m_Size)
		, m_Dynamic(other.m_Dynamic)
	{
		other.m_Count = 0;
		other.m_Size = 0;
		other.m_Dynamic = false;
	}

	IndexBuffer& IndexBuffer::operator=(IndexBuffer&& other) noexcept
	{
		if (this != &other)
		{
			if (m_BufferID != 0)
			{
				GLCall(glDeleteBuffers(1, &m_BufferID));
				m_BufferID = 0;
			}

			m_BufferID = std::exchange(other.m_BufferID, 0);
			m_Count = other.m_Count;
			m_Size = other.m_Size;
			m_Dynamic = other.m_Dynamic;

			other.m_Count = 0;
			other.m_Size = 0;
			other.m_Dynamic = false;
		}

		return *this;
	}

	IndexBuffer::~IndexBuffer()
	{
		if (m_BufferID != 0)
		{
			GLCall(glDeleteBuffers(1, &m_BufferID));
			m_BufferID = 0;
		}
	}

	void IndexBuffer::Bind() const
	{
		GLCall(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_BufferID));
	}

	void IndexBuffer::Unbind() const
	{
		GLCall(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0));
	}
}
