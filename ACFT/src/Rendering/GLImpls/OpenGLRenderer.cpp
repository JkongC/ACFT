module;

#include <glew.h>
#include <glfw3.h>

#include <entt/entity/registry.hpp>

module Renderer:OpenGLRenderer;

import Types;
import Tesselator;
import UUID;
import Log;
import Window;
import Camera;
import Event;
import Timer;
import LockfreeQueue;
import :GLVertexArray;
import :GLIndexBuilder;
import :GLTexture;
import :GLShader;
import TemplateHelper.Variant;

#include "gldbg.h"

namespace ACFT
{	
	using namespace GLImplementations;

	OpenGLRenderer::OpenGLRenderer()
		: m_CurrentPrimitive(cube)
	{
		InitContext();
	}
	
	void OpenGLRenderer::DrawTesselator(const Tesselator& tesselator)
	{
		if (!m_RenderContext.shader || !m_RenderContext.camera)
		{
			ACFT_LOG_ERROR("[GLRenderer] Shader or camera is not set; skipping draw.");
			return;
		}

		bool immediate_draw = false;
		
		auto vao_it = this->m_VAOs.find(tesselator.GetMode());
		if (vao_it == this->m_VAOs.end())
		{
			ACFT_LOG_ERROR("[GLRenderer] {} VAO uninitialized!", PrimitiveToString(tesselator.GetMode()));
			return;
		}
		auto vbo_it = this->m_VBOs.find(tesselator.GetMode());
		if (vbo_it == this->m_VBOs.end())
		{
			ACFT_LOG_ERROR("[GLRenderer] {} VBO uninitialized!", PrimitiveToString(tesselator.GetMode()));
			return;
		}

		VertexArray& vao = vao_it->second;
		VertexBuffer& vbo = vbo_it->second;

		vao.Bind();
		vbo.Bind();

		GLuint shader_id;
		RenderObjectIdentifier _id = m_RenderContext.shader->GetIdentifier();
		shader_id = TemplateHelper::Variant::ValueOr<unsigned int>(_id, 0);

		auto shader_it = m_ShaderCache.find(shader_id);
		if (shader_it == m_ShaderCache.end())
		{
			ACFT_LOG_ERROR("[GLRenderer] Shader {} is not in the shader cache; skipping draw.", shader_id);
			return;
		}

		auto& [id, shader] = *shader_it;
		shader.Bind();

		auto [vp_width, vp_height] = m_Window->GetUserAreaSize();
		shader.SetUniformMat4f("mvp", m_RenderContext.camera->GetVPMatrix(vp_width, vp_height));

		auto& vertices = tesselator.GetVertices();
		for (const Scope<Vertex>& vtx : vertices)
		{
			while (immediate_draw || !vbo.Submit(*vtx))
			{
				GLCall(glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(vbo.GetCurrentVertexCount() / VertexCountPerPrimitive(tesselator.GetMode()) * IndexCountPerPrimitive(tesselator.GetMode())),
					GL_UNSIGNED_INT, nullptr));

				vbo.Clear();
				immediate_draw = false;
			}
		}
	}

	void OpenGLRenderer::DrawSprite(const Sprite& sprite, float xpos, float ypos, float width, float height)
	{
		auto& texture = sprite.GetCurrentImage();
		if (auto* idptr = std::get_if<unsigned int>(&texture.identifier))
		{
			unsigned int atlas_texture_id = *idptr;

			GLTexture::Bind(atlas_texture_id);
			Tesselator tesselator{ Primitive::square };

			auto& uv = texture.info.uv_coords;

			tesselator.NewVertex()
				.Pos(xpos, ypos, 0.0f)
				.UVCoords(uv.min_u, uv.max_v);
			tesselator.NewVertex()
				.Pos(xpos, ypos - height, 0.0f)
				.UVCoords(uv.min_u, uv.min_v);
			tesselator.NewVertex()
				.Pos(xpos + width, ypos - height, 0.0f)
				.UVCoords(uv.max_u, uv.min_v);
			tesselator.NewVertex()
				.Pos(xpos + width, ypos, 0.0f)
				.UVCoords(uv.max_u, uv.max_v);

			DrawTesselator(tesselator);
		}
		else
		{
			ACFT_LOG_WARN("[Renderer] Trying to draw a sprite without a texture!");
		}
			
	}

	void OpenGLRenderer::DrawPipeline(Ref<RenderPipeline> pipeline)
	{
		using namespace TemplateHelper::Variant;
		
		if (!pipeline)
			return;
		
		for (auto& pip : *pipeline)
		{
			if (pip.shader)
			{
				m_RenderContext.shader = pip.shader;
			}

			for (auto& pass : pip.passes)
			{
				if (pass.viewport.x != -1)
				{
					auto& [x, y, w, h] = pass.viewport;
					glViewport(x, y, w, h);
				}
				
				if (pass.texture)
				{
					auto& t = *pass.texture;
					GLTexture::Bind(ValueOr<unsigned int>(pass.texture->identifier, 0));
				}

				switch (pass.pre_op)
				{
				case RenderOp::clear_all:
					glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
					break;
				case RenderOp::clear_color:
					glClear(GL_COLOR_BUFFER_BIT);
					break;
				case RenderOp::clear_depth:
					glClear(GL_DEPTH_BUFFER_BIT);
					break;
				}

				if (pass.camera)
				{
					m_RenderContext.camera = pass.camera;
				}

				if (IsType<Ref<Tesselator>>(pass.object))
				{
					if (auto tes = ValueOr<Ref<Tesselator>>(pass.object, {}))
					{
						DrawTesselator(*tes);
					}
				}
				else if (IsType<RenderPass::SpriteDrawInfo>(pass.object))
				{
					auto& [sprite, x, y, w, h] = Value<RenderPass::SpriteDrawInfo>(pass.object);
					if (sprite)
					{
						DrawSprite(*sprite, x, y, w, h);
					}
				}

				switch (pass.post_op)
				{
				case RenderOp::clear_all:
					glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
					break;
				case RenderOp::clear_color:
					glClear(GL_COLOR_BUFFER_BIT);
					break;
				case RenderOp::clear_depth:
					glClear(GL_DEPTH_BUFFER_BIT);
					break;
				}
			}
		}
	}

	RenderAPI OpenGLRenderer::GetRenderAPI()
	{
		return RenderAPI::OpenGL;
	}

	void OpenGLRenderer::InitContext()
	{
		VertexBufferLayout basic_layout;
		basic_layout.Push<float>(3); // position
		basic_layout.Push<float>(2); // uv coords
		
		InitBuffers<Primitive::point>(basic_layout);
		InitBuffers<Primitive::triangle>(basic_layout);
		InitBuffers<Primitive::triangle_fan>(basic_layout);
		InitBuffers<Primitive::square>(basic_layout);
		InitBuffers<Primitive::cube>(basic_layout);
	}

	void OpenGLRenderer::BeginScene()
	{
		Clear();
	}

	void OpenGLRenderer::EndScene()
	{
		for (auto& [primitive, vao] : m_VAOs)
		{
			auto& [p, vbo] = *this->m_VBOs.find(primitive);
			vao.Bind();
			vbo.Bind();
			
			GLCall(glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(vbo.GetCurrentVertexCount() / VertexCountPerPrimitive(primitive) * IndexCountPerPrimitive(primitive)),
				GL_UNSIGNED_INT, nullptr));

			vbo.Clear();
		}

		if (auto event_opt = m_EventQueue.Pop())
		{
			Ref<Event> event = event_opt.value();
			if (auto* info = event->GetInfo<WindowSizeInfo>())
			{
				GLCall(glViewport(0, 0, info->width, info->height));
			}
		}

		SwapWindowFrameBuffers();
	}

	void OpenGLRenderer::SetClearColor(float r, float g, float b, float a)
	{
		glClearColor(r, g, b, a);
	}

	void OpenGLRenderer::SetPrimitive(Primitive primitive)
	{
		this->m_CurrentPrimitive = primitive;
	}

	void OpenGLRenderer::SwapWindowFrameBuffers()
	{
		m_Window->SwapFrameBuffers();
	}

	void OpenGLRenderer::Clear()
	{
		glClear(GL_COLOR_BUFFER_BIT);
	}

	void OpenGLRenderer::EnableVSync()
	{
		glfwSwapInterval(1);
	}

	void OpenGLRenderer::DisableVSync()
	{
		glfwSwapInterval(0);
	}

	void OpenGLRenderer::EnableBlend()
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	void OpenGLRenderer::DisableBlend()
	{
		glDisable(GL_BLEND);
	}

	void OpenGLRenderer::SetWindowDrawArea(WindowDrawArea area)
	{
		if (area == WindowDrawArea::user)
		{
			UserAreaRect area = m_Window->GetUserArea();
			int window_width = m_Window->GetWidth();
			int window_height = m_Window->GetHeight();

			int x, y, width, height;
			if (area.use_percentage)
			{
				x = static_cast<int>(window_width * area.left);
				y = static_cast<int>(window_height * area.bottom);
				width = static_cast<int>(window_width - window_width * area.right - x);
				height = static_cast<int>(window_height - window_height * area.top - y);
			}
			else
			{
				x = static_cast<int>(area.left);
				y = static_cast<int>(area.bottom);
				width = static_cast<int>(window_width - x - area.right);
				height = static_cast<int>(window_height - y - area.top);
			}

			glViewport(x, y, width, height);
		}
		else
		{
			glViewport(0, 0, m_Window->GetWidth(), m_Window->GetHeight());
		}
	}

	RenderObjectIdentifier OpenGLRenderer::MakeTexture(Ref<Atlas> atlas)
	{
		Scope<GLTexture> texture = MakeScope<GLTexture>(atlas);
		unsigned int id = texture->GetID();
		m_TextureCache.try_emplace(id, std::move(*texture));
		return id;
	}

	RenderObjectIdentifier OpenGLRenderer::MakeTexture(Ref<Image> img)
	{
		Scope<GLTexture> texture = MakeScope<GLTexture>(img);
		unsigned int id = texture->GetID();
		m_TextureCache.try_emplace(id, std::move(*texture));
		return id;
	}

	RenderObjectIdentifier OpenGLRenderer::MakeShader(const std::filesystem::path& shader_path, ShaderLang language, ShaderType type)
	{
		Scope<GLShader> shader = MakeScope<GLShader>(shader_path);
		unsigned int id = TemplateHelper::Variant::Value<unsigned int>(shader->GetIdentifier());
		m_ShaderCache.try_emplace(id, std::move(*shader));
		return id;
	}

	RenderObjectIdentifier OpenGLRenderer::MakeBasicShader()
	{
		Scope<GLShader> shader = MakeScope<GLShader>();
		unsigned int id = TemplateHelper::Variant::Value<unsigned int>(shader->GetIdentifier());
		m_ShaderCache.try_emplace(id, std::move(*shader));
		return id;
	}

	RenderObjectIdentifier OpenGLRenderer::MakeFrameBuffer(int width, int height)
	{
		Scope<GLFrameBuffer> fbo = MakeScope<GLFrameBuffer>(width, height);
		unsigned int id = fbo->GetID();
		m_FrameBufferCache.try_emplace(id, std::move(*fbo));
		return id;
	}
}
