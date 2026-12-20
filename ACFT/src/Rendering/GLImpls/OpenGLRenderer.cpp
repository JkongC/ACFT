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

	namespace
	{
		GLenum ToGLDrawMode(Primitive primitive)
		{
			switch (primitive)
			{
			case Primitive::point:
				return GL_POINTS;
			case Primitive::line:
				return GL_LINES;
			case Primitive::triangle:
			case Primitive::triangle_fan: // Indexed as a triangle list by IndexGenerator<TriangleFan>.
			case Primitive::square:
			case Primitive::cube:
				return GL_TRIANGLES;
			default:
				return GL_TRIANGLES;
			}
		}
	}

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

		const Primitive mode = tesselator.GetMode();
		auto vao_it = this->m_VAOs.find(mode);
		if (vao_it == this->m_VAOs.end())
		{
			ACFT_LOG_ERROR("[GLRenderer] {} VAO uninitialized!", PrimitiveToString(mode));
			return;
		}
		auto vbo_it = this->m_VBOs.find(mode);
		if (vbo_it == this->m_VBOs.end())
		{
			ACFT_LOG_ERROR("[GLRenderer] {} VBO uninitialized!", PrimitiveToString(mode));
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

		// Use the same pixel size as the viewport set by SetWindowDrawArea (or the
		// resize drain in EndScene). Before either runs, the GL default viewport is
		// the window's client area.
		int vp_width = m_ViewportWidth;
		int vp_height = m_ViewportHeight;
		if (!m_HasViewport)
		{
			vp_width = m_Window->GetWidth();
			vp_height = m_Window->GetHeight();
		}
		shader.SetUniformMat4f("mvp", m_RenderContext.camera->GetVPMatrix(
			static_cast<float>(vp_width), static_cast<float>(vp_height)));

		// Draw immediately in call order. A deferred per-primitive flush used to
		// merge sprites and lose texture/state order; texture and shader state now
		// stay valid for the duration of this draw.
		vbo.Clear();

		const auto draw_batch = [&]() -> bool
		{
			const size_t index_count = IndexCountForVertices(mode, vbo.GetCurrentVertexCount());
			if (index_count == 0)
				return true;

			const size_t index_buffer_count = vao.GetIndexBuffer()->GetCount();
			if (index_count > index_buffer_count)
			{
				ACFT_LOG_ERROR("[GLRenderer] Draw needs {} indices but the {} EBO only has {}; skipping draw.",
					index_count, PrimitiveToString(mode), index_buffer_count);
				return false;
			}

			GLCall(glDrawElements(ToGLDrawMode(mode), static_cast<GLsizei>(index_count), GL_UNSIGNED_INT, nullptr));
			return true;
		};

		auto& vertices = tesselator.GetVertices();
		for (const Scope<Vertex>& vtx : vertices)
		{
			if (!vbo.Submit(*vtx))
			{
				if (!draw_batch())
					return;
				vbo.Clear();

				if (!vbo.Submit(*vtx))
				{
					ACFT_LOG_ERROR("[GLRenderer] Vertex submission was rejected (vertex {} bytes, {} VBO {} bytes); check layout/capacity; skipping remaining vertices.",
						vtx->GetSize(), PrimitiveToString(mode), vbo.GetMaxSize());
					return;
				}
			}
		}

		draw_batch();
		vbo.Clear();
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
		InitBuffers<Primitive::line>(basic_layout);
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
		WindowSizeInfo latest_resize{};
		bool has_resize = false;

		// Drain every resize received since the last frame and apply only the
		// newest valid viewport. The bounded queue (dispose_head) may already have
		// dropped older entries; the newest is the one that matters for this frame.
		while (auto event_opt = m_EventQueue.Pop())
		{
			Ref<Event> event = *event_opt;
			if (!event)
				continue;

			if (auto* info = event->GetInfo<WindowSizeInfo>())
			{
				latest_resize = *info;
				has_resize = true;
			}
		}

		if (has_resize)
		{
			GLCall(glViewport(0, 0, latest_resize.width, latest_resize.height));
			// The drain sets the whole-window viewport; keep the size handed to the
			// camera in sync until SetWindowDrawArea is called again.
			m_ViewportWidth = latest_resize.width;
			m_ViewportHeight = latest_resize.height;
			m_HasViewport = true;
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
		int x = 0, y = 0;
		int width = m_Window->GetWidth();
		int height = m_Window->GetHeight();

		if (area == WindowDrawArea::user)
		{
			const UserAreaRect& user_area = m_Window->GetUserArea();

			if (user_area.use_percentage)
			{
				x = static_cast<int>(width * user_area.left);
				y = static_cast<int>(height * user_area.bottom);
				const int user_width = static_cast<int>(width - width * user_area.right - x);
				const int user_height = static_cast<int>(height - height * user_area.top - y);
				width = user_width;
				height = user_height;
			}
			else
			{
				x = static_cast<int>(user_area.left);
				y = static_cast<int>(user_area.bottom);
				width = static_cast<int>(width - x - user_area.right);
				height = static_cast<int>(height - y - user_area.top);
			}
		}

		GLCall(glViewport(x, y, width, height));
		m_ViewportWidth = width;
		m_ViewportHeight = height;
		m_HasViewport = true;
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
		if (id == 0)
		{
			ACFT_LOG_ERROR("[GLRenderer] Failed to create shader '{}'; it was not cached.", shader_path.string());
			return id;
		}
		m_ShaderCache.try_emplace(id, std::move(*shader));
		return id;
	}

	RenderObjectIdentifier OpenGLRenderer::MakeBasicShader()
	{
		Scope<GLShader> shader = MakeScope<GLShader>();
		unsigned int id = TemplateHelper::Variant::Value<unsigned int>(shader->GetIdentifier());
		if (id == 0)
		{
			ACFT_LOG_ERROR("[GLRenderer] Failed to create the basic shader; it was not cached.");
			return id;
		}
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
