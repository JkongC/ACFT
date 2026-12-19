module;

#include <glew.h>
#include <glfw3.h>

#include <entt/entity/registry.hpp>

#include <utility>

module Renderer:GLVertexBuffer;

import Log;
import Vertex;

#include "gldbg.h"

namespace GLImplementations
{
	VertexBuffer::VertexBuffer()
	{
		GLCall(glGenBuffers(1, &m_BufferID));
	}
	
	VertexBuffer::VertexBuffer(size_t max_size)
		: m_MaxBufferSize(max_size)
	{
		GLCall(glGenBuffers(1, &m_BufferID));
		Bind();
		GLCall(glBufferData(GL_ARRAY_BUFFER, m_MaxBufferSize, nullptr, GL_DYNAMIC_DRAW));
		Unbind();
	}

	VertexBuffer::VertexBuffer(VertexBuffer&& other) noexcept
		: m_BufferID(std::exchange(other.m_BufferID, 0))
		, m_MaxBufferSize(other.m_MaxBufferSize)
		, m_CurrentSize(other.m_CurrentSize)
		, m_CurrentVertexCount(other.m_CurrentVertexCount)
	{
		other.m_MaxBufferSize = 0;
		other.m_CurrentSize = 0;
		other.m_CurrentVertexCount = 0;
	}

	VertexBuffer& VertexBuffer::operator=(VertexBuffer&& other) noexcept
	{
		if (this != &other)
		{
			if (m_BufferID != 0)
				glDeleteBuffers(1, &m_BufferID);

			m_BufferID = std::exchange(other.m_BufferID, 0);
			m_MaxBufferSize = other.m_MaxBufferSize;
			m_CurrentSize = other.m_CurrentSize;
			m_CurrentVertexCount = other.m_CurrentVertexCount;

			other.m_MaxBufferSize = 0;
			other.m_CurrentSize = 0;
			other.m_CurrentVertexCount = 0;
		}

		return *this;
	}

	VertexBuffer::~VertexBuffer()
	{
		if (m_BufferID != 0)
		{
			glDeleteBuffers(1, &m_BufferID);
			m_BufferID = 0;
		}
	}

	void VertexBuffer::Init(size_t max_size)
	{
		m_MaxBufferSize = max_size;
		m_CurrentSize = 0;
		m_CurrentVertexCount = 0;
		Bind();
		GLCall(glBufferData(GL_ARRAY_BUFFER, m_MaxBufferSize, nullptr, GL_DYNAMIC_DRAW));
		Unbind();
	}

	void VertexBuffer::Bind() const
	{
		glBindBuffer(GL_ARRAY_BUFFER, m_BufferID);
	}

	void VertexBuffer::Unbind() const
	{
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	bool VertexBuffer::Submit(const ACFT::Vertex& vtx)
	{
		constexpr size_t expected_size = sizeof(ACFT::VertexPos) + sizeof(ACFT::VertexUVCoords);
		if (vtx.GetSize() != expected_size)
		{
			ACFT_LOG_ERROR("[GLVertexBuffer] Unsupported vertex layout: {} bytes, expected Pos+UV ({} bytes).",
				vtx.GetSize(), expected_size);
			return false;
		}

		if (vtx.GetSize() > GetRemainingSize())
			return false;

		PushSingleAttribute<ACFT::VertexPos>(vtx);
		PushSingleAttribute<ACFT::VertexUVCoords>(vtx);

		this->m_CurrentVertexCount++;

		return true;
	}

	void VertexBuffer::Clear()
	{
		this->m_CurrentSize = 0;
		this->m_CurrentVertexCount = 0;
	}
}
