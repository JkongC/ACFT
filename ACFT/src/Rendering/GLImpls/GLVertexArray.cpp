module;

#include <glew.h>
#include <glfw3.h>

#include <utility>

module Renderer:GLVertexArray;

import Types;

import Log;

#include "gldbg.h"

namespace GLImplementations
{
	using namespace ACFT;
	VertexArray::VertexArray(const VertexBufferLayout& layout, const VertexBuffer& vbo, IndexBuffer&& ibo)
		: m_IBO(MakeRef<IndexBuffer>(std::move(ibo)))
	{
		glGenVertexArrays(1, &m_ArrayID);
		Init(vbo, layout);
	}

	VertexArray::VertexArray(const VertexBufferLayout& layout, const Ref<VertexBuffer>& vbo, const Ref<IndexBuffer>& ibo)
		: m_IBO(ibo)
	{
		glGenVertexArrays(1, &m_ArrayID);
		Init(*vbo, layout);
	}

	VertexArray::VertexArray(VertexArray&& other) noexcept
		: m_IBO(std::move(other.m_IBO))
		, m_ArrayID(std::exchange(other.m_ArrayID, 0))
	{
	}

	VertexArray& VertexArray::operator=(VertexArray&& other) noexcept
	{
		if (this != &other)
		{
			if (m_ArrayID != 0)
				glDeleteVertexArrays(1, &m_ArrayID);

			m_IBO = std::move(other.m_IBO);
			m_ArrayID = std::exchange(other.m_ArrayID, 0);
		}

		return *this;
	}

	void VertexArray::Init(const VertexBuffer& vbo, const VertexBufferLayout& layout) const
	{
		Bind();
		vbo.Bind();
		if (m_IBO)
			m_IBO->Bind();
		const auto& elements = layout.GetElements();
		uintptr_t offset = 0;
		for (unsigned int i = 0; i < elements.size(); i++) {
			const auto& element = elements[i];
			GLCall(glEnableVertexAttribArray(i));
			GLCall(glVertexAttribPointer(i, static_cast<GLsizei>(element.count), element.type,
				element.normalized, static_cast<GLsizei>(layout.GetStride()), reinterpret_cast<const void*>(offset)));
			offset += element.count * VertexBufferElement::GetSizeOfType(element.type);
		}
		Unbind();
		vbo.Unbind();
		if (m_IBO)
			m_IBO->Unbind();
	}

	VertexArray::~VertexArray()
	{
		if (m_ArrayID != 0)
		{
			glDeleteVertexArrays(1, &m_ArrayID);
			m_ArrayID = 0;
		}
	}

	void VertexArray::Bind() const
	{
		glBindVertexArray(m_ArrayID);
	}

	void VertexArray::Unbind() const
	{
		glBindVertexArray(0);
	}
}
