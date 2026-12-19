module;

#include "Platform.h"

export module Vertex;

// Vertex stores attributes in an entt registry; importers need the entt
// declarations as well (not just the module's private global fragment).
export import Base.entt;
import Log;

namespace ACFT
{
	export struct VertexPos
	{
		float x;
		float y;
		float z;
	};

	export struct VertexUVCoords
	{
		float u;
		float v;
	};
	
	export class Vertex
	{
	public:
		ACFT_API Vertex();
		ACFT_API Vertex(const Vertex&);
		ACFT_API Vertex(Vertex&&) noexcept;

		ACFT_API ~Vertex();

		ACFT_API void SetPos(float x, float y, float z);
		ACFT_API void SetUVCoords(float u, float v);

		/**
		 * Get a specific attribute of the vertex.
		 * 
		 * \return The pointer to the actual attribute. Nullptr if it doesn't exist.
		 */
		template<typename Attribute>
		Attribute* GetAttribute() const
		{
			return Vertex::g_Manager.try_get<Attribute>(this->m_InternalID);
		}

		ACFT_API size_t GetSize() const;

	private:
		template<typename... Components>
		static void CopyComponents(entt::entity src, entt::entity dst)
		{
			([&] {
				if (auto* cpn = Vertex::g_Manager.try_get<Components>(src))
				{
					Vertex::g_Manager.emplace_or_replace<Components>(dst, *cpn);
				}
			}(), ...);
		}

	private:
		entt::entity m_InternalID;
		static inline entt::registry g_Manager;
	};

	export class VertexBuilder
	{
	public:
		ACFT_API VertexBuilder& Pos(float x, float y, float z);
		ACFT_API VertexBuilder& UVCoords(float u, float v);

		~VertexBuilder();

	private:
		friend class Vertex;
		friend class Tesselator;
		VertexBuilder(Vertex& vtx) : r_Vtx(vtx) {}

	private:
		Vertex& r_Vtx;
	};
}
