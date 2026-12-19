module;

#include <glew.h>
#include <glfw3.h>

export module Renderer:GLFrameBuffer;

import Types;

namespace GLImplementations
{
	export class GLFrameBuffer
	{
	public:
		GLFrameBuffer(int width, int height);
		GLFrameBuffer(const GLFrameBuffer&) = delete;
		GLFrameBuffer& operator=(const GLFrameBuffer&) = delete;
		GLFrameBuffer(GLFrameBuffer&& other) noexcept;
		GLFrameBuffer& operator=(GLFrameBuffer&& other) noexcept;
		~GLFrameBuffer();

		void Bind();
		void Unbind();

		GLuint GetID() const { return m_ID; }

		GLuint GetRenderBuffer() const { return m_RenderBufferID; }
		GLuint GetTexture() const { return m_TextureID; }

	private:
		void Release() noexcept;

	private:
		GLuint m_ID{ 0 };
		GLuint m_RenderBufferID{ 0 };
		GLuint m_TextureID{ 0 };
	};
}
