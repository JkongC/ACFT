module;

#include <string>
#include <unordered_map>

module Shader;

import Types;
import Config;
import Log;
import Renderer;

namespace ACFT
{
	Ref<Shader> Shader::Create(const std::filesystem::path& shader_path, ShaderLang language, ShaderType type)
	{
		Shader* shader = new Shader(shader_path, language, type);
		return Ref<Shader>(shader);
	}

	Ref<Shader> Shader::CreateBasic()
	{
		Shader* shader = new Shader();
		return Ref<Shader>(shader);
	}

	Shader::Shader(const std::filesystem::path& shader_path, ShaderLang language, ShaderType type)
		: m_Path(shader_path), m_Lang(language), m_Type(type)
	{
		m_Identifier = Renderer::Get()->MakeShader(m_Path, m_Lang, m_Type);
	}

	Shader::Shader()
		: m_Path()
	{
		switch (Config::GetRenderAPI())
		{
		case RenderAPI::OpenGL:
			m_Lang = ShaderLang::GLSL;
			m_Type = ShaderType::glsl_mixed;
			m_Identifier = Renderer::Get()->MakeBasicShader();
			break;
		default:
			break;
		}
	}

	RenderObjectIdentifier Shader::GetIdentifier() const
	{
		return m_Identifier;
	}

	void ShaderLib::Init()
	{
		if (ShaderLib::s_Initialized)
		{
			ACFT_LOG_WARN("ShaderLib is already initialized!");
			return;
		}
		
		ShaderLib::s_Shaders.try_emplace("basic", Shader::CreateBasic());

		const std::filesystem::path shader_path = Config::GetShaderPath();
		std::error_code ec;
		if (std::filesystem::is_directory(shader_path, ec))
		{
			for (std::filesystem::recursive_directory_iterator it(shader_path, ec), end;
				!ec && it != end; it.increment(ec))
			{
				if (!it->is_regular_file(ec))
					continue;
				Ref<Shader> shader = Shader::Create(it->path());
				const RenderObjectIdentifier identifier = shader->GetIdentifier();
				if (auto* id = std::get_if<unsigned int>(&identifier); id != nullptr && *id != 0)
				{
					ShaderLib::s_Shaders.try_emplace(it->path().stem().string(), std::move(shader));
				}
				else
				{
					ACFT_LOG_ERROR("[ShaderLib] Failed to load shader '{}'; it was not registered.", it->path().string());
				}
			}

			if (ec)
				ACFT_LOG_WARN("[ShaderLib] Failed while scanning the shader directory: {}", ec.message());
		}
		else
		{
			ACFT_LOG_WARN("[ShaderLib] Shader directory '{}' is unavailable; only the basic shader was loaded.", shader_path.string());
		}

		ShaderLib::s_Initialized = true;
	}

	void ShaderLib::Cleanup()
	{
		// Shader identifiers belong to the renderer's GLShader cache. Drop all
		// Ref<Shader> handles before that cache is destroyed so a later Init
		// cannot reuse stale identifiers.
		ShaderLib::s_Shaders.clear();
		ShaderLib::s_Initialized = false;
	}

	Ref<Shader> ShaderLib::GetShader(std::string_view shader_name)
	{
		auto& shaders = ShaderLib::s_Shaders;
		if (auto it = shaders.find(shader_name);
			it != shaders.end())
		{
			return it->second;
		}
		else
		{
			ACFT_LOG_ERROR("Trying to get an unexisted shader \"{}\"!", shader_name);
			return nullptr;
		}
	}

	Ref<Shader> ShaderLib::GetBasicShader()
	{
		return ShaderLib::GetShader("basic");
	}
}
