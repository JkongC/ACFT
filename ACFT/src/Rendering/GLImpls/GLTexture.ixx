export module Renderer:GLTexture;

import Types;
import Atlas;

namespace GLImplementations
{
	using namespace ACFT;

	export class GLTexture
	{
	public:
		GLTexture(Ref<Atlas> atlas);
		GLTexture(Ref<Image> img);
		GLTexture(const GLTexture&) = delete;
		GLTexture& operator=(const GLTexture&) = delete;
		GLTexture(GLTexture&& other) noexcept;
		GLTexture& operator=(GLTexture&& other) noexcept;
		~GLTexture();

		inline unsigned int GetID() const { return m_ID; }

		static void Bind(unsigned int id);
		static void Unbind(unsigned int id);

		void Bind() const;
		void Unbind() const;

	private:
		int m_Width{ 0 };
		int m_Height{ 0 };
		unsigned int m_ID{ 0 };
	};
}
