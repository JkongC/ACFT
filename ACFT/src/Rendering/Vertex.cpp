module;

#include <entt/entity/registry.hpp>

module Vertex;

import Log;

namespace ACFT
{
	
	Vertex::Vertex()
		: m_InternalID(Vertex::g_Manager.create())
	{ }

	Vertex::Vertex(const Vertex& other)
		: m_InternalID(Vertex::g_Manager.create())
	{
		CopyComponents<VertexPos, VertexUVCoords>(other.m_InternalID, this->m_InternalID);
	}

	Vertex::Vertex(Vertex&& other) noexcept
	{
		this->m_InternalID = other.m_InternalID;
		other.m_InternalID = entt::null;
	}

	Vertex::~Vertex()
	{
		if (this->m_InternalID != entt::null)
			Vertex::g_Manager.destroy(this->m_InternalID);
	}

	size_t Vertex::GetSize() const
	{
		// The renderer's only layout is Pos + UV. Derive the size from the
		// components that are actually present so repeated Setters or copies
		// cannot make the capacity check drift from the written bytes.
		size_t size = 0;
		if (Vertex::g_Manager.try_get<VertexPos>(this->m_InternalID) != nullptr)
			size += sizeof(VertexPos);
		if (Vertex::g_Manager.try_get<VertexUVCoords>(this->m_InternalID) != nullptr)
			size += sizeof(VertexUVCoords);
		return size;
	}

	void Vertex::SetPos(float x, float y, float z)
	{
		Vertex::g_Manager.emplace_or_replace<VertexPos>(this->m_InternalID, x, y, z);
	}

	void Vertex::SetUVCoords(float u, float v)
	{
		Vertex::g_Manager.emplace_or_replace<VertexUVCoords>(this->m_InternalID, u, v);
	}

	VertexBuilder& VertexBuilder::Pos(float x, float y, float z)
	{
		r_Vtx.SetPos(x, y, z);
		return *this;
	}

	VertexBuilder& VertexBuilder::UVCoords(float u, float v)
	{
		r_Vtx.SetUVCoords(u, v);
		return *this;
	}

	VertexBuilder::~VertexBuilder()
	{
		
	}
}
