module;

#include <glew.h>
#include <glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

export module Renderer:OpenGLRenderer;

import <string>;
import <unordered_map>;

import Types;
import Renderer;
import Tesselator;
import Atlas;
import Window;
import Shader;
import Log;
import :GLVertexBuffer;
import :GLVertexArray;
import :GLTexture;
import :GLShader;
import :GLFrameBuffer;

#include "gldbg.h"

namespace ACFT
{
	export constexpr size_t defaultPrimitivePerDraw = 1000;
	
	using namespace GLImplementations;
	export class OpenGLRenderer : public Renderer
	{
	public:
		void DrawTesselator(const Tesselator& tesselator) override;
		void DrawSprite(const Sprite& sprite, float xpos, float ypos, float width, float height) override;
		void DrawPipeline(Ref<RenderPipeline> pipeline) override;

		void BeginScene() override;
		void EndScene() override;

		void SetClearColor(float r, float g, float b, float a) override;
		void SetPrimitive(Primitive primitive) override;

		virtual void SwapWindowFrameBuffers() override;
		virtual void Clear() override;

		virtual void EnableVSync() override;
		virtual void DisableVSync() override;

		virtual void EnableBlend() override;
		virtual void DisableBlend() override;

		RenderAPI GetRenderAPI() override;

		virtual void SetWindowDrawArea(WindowDrawArea area) override;

		OpenGLRenderer();

	protected:
		RenderObjectIdentifier MakeTexture(Ref<Atlas> atlas) override;
		RenderObjectIdentifier MakeTexture(Ref<Image> img) override;

		RenderObjectIdentifier MakeShader(const std::filesystem::path& shader_path, ShaderLang language = ShaderLang::GLSL, ShaderType type = ShaderType::glsl_mixed) override;
		RenderObjectIdentifier MakeBasicShader() override;

		RenderObjectIdentifier MakeFrameBuffer(int width, int height) override;

	private:
		void InitContext();

		static constexpr size_t VertexCapacityFor(Primitive primitive, size_t primitive_count)
		{
			if (primitive == Primitive::triangle_fan)
				return primitive_count > 0 ? primitive_count + 2 : 0;
			return primitive_count * VertexCountPerPrimitive(primitive);
		}

		static constexpr size_t IndexCountForVertices(Primitive primitive, size_t vertex_count)
		{
			if (primitive == Primitive::triangle_fan)
				return vertex_count >= 3 ? (vertex_count - 2) * IndexCountPerPrimitive(primitive) : 0;

			const size_t per_primitive = VertexCountPerPrimitive(primitive);
			return per_primitive == 0 ? 0 : (vertex_count / per_primitive) * IndexCountPerPrimitive(primitive);
		}

		template<Primitive primitive>
		void InitBuffers(const VertexBufferLayout& layout)
		{
			IndexBuffer index;
			index.GenerateByMode<primitive>(static_cast<unsigned int>(defaultPrimitivePerDraw));

			// VertexBuffer's capacity is in bytes. Size both buffers for the same
			// number of primitives so every submitted vertex has an index to draw it.
			const size_t vertex_capacity = VertexCapacityFor(primitive, defaultPrimitivePerDraw);
			const size_t byte_capacity = vertex_capacity * layout.GetStride();
			auto [it, success] = this->m_VBOs.try_emplace(primitive, byte_capacity);
			auto& vbo = it->second;
			this->m_VAOs.try_emplace(primitive, layout, vbo, std::move(index));
		}

	private:
		// Destruction runs in reverse declaration order: VBOs must outlive the VAOs
		// (and the IndexBuffers they own through m_IBO), so declare VBOs first.
		std::unordered_map<Primitive, VertexBuffer> m_VBOs;
		std::unordered_map<Primitive, VertexArray> m_VAOs;

		std::unordered_map<GLuint, GLTexture> m_TextureCache;
		std::unordered_map<GLuint, GLShader> m_ShaderCache;

		std::unordered_map<GLuint, GLFrameBuffer> m_FrameBufferCache;
		
		Primitive m_CurrentPrimitive;
		// Pixel size of the viewport most recently set by SetWindowDrawArea (or
		// the resize drain in EndScene). DrawTesselator hands the same size to the
		// camera so its projection matches the viewport actually in use (REN-06).
		int m_ViewportWidth = 0;
		int m_ViewportHeight = 0;
		bool m_HasViewport = false;
	};
}
