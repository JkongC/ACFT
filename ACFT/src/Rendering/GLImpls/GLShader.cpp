module;

#include <glew.h>
#include <glfw3.h>
#include <sstream>
#include <fstream>
#include <utility>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

module Renderer:GLShader;

import <string>;
import <filesystem>;
import Log;
import Shader;

#include "gldbg.h"

namespace GLImplementations
{
	namespace
	{
		std::string GetShaderLog(unsigned int shader)
		{
			int length = 0;
			glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
			if (length <= 0)
				return {};

			std::string log(static_cast<size_t>(length), '\0');
			glGetShaderInfoLog(shader, length, nullptr, log.data());
			return log;
		}

		std::string GetProgramLog(unsigned int program)
		{
			int length = 0;
			glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
			if (length <= 0)
				return {};

			std::string log(static_cast<size_t>(length), '\0');
			glGetProgramInfoLog(program, length, nullptr, log.data());
			return log;
		}
	}

	GLShader::GLShader()
		: m_Path()
	{
		m_Identifier = CreateBasicShader();
	}
	
	GLShader::GLShader(const std::filesystem::path& filepath)
		: m_Path(filepath)
	{
		m_Identifier = CreateShader();
	}

	GLShader::GLShader(GLShader&& other) noexcept
		: m_Path(std::move(other.m_Path))
		, m_Identifier(std::exchange(other.m_Identifier, 0))
		, m_UniformLocationCache(std::move(other.m_UniformLocationCache))
	{
		other.m_UniformLocationCache.clear();
	}

	GLShader& GLShader::operator=(GLShader&& other) noexcept
	{
		if (this != &other)
		{
			if (m_Identifier != 0)
			{
				GLCall(glDeleteProgram(m_Identifier));
				m_Identifier = 0;
			}

			m_Path = std::move(other.m_Path);
			m_Identifier = std::exchange(other.m_Identifier, 0);
			m_UniformLocationCache = std::move(other.m_UniformLocationCache);
			other.m_UniformLocationCache.clear();
		}

		return *this;
	}

	GLShader::~GLShader()
	{
		if (m_Identifier != 0)
		{
			GLCall(glDeleteProgram(m_Identifier));
			m_Identifier = 0;
		}
	}

	void GLShader::Bind() const
	{
		if (m_Identifier == 0)
		{
			ACFT_LOG_ERROR("[GLShader] Trying to bind an invalid shader program.");
			return;
		}
		GLCall(glUseProgram(m_Identifier));
	}

	void GLShader::Unbind() const
	{
		GLCall(glUseProgram(0));
	}

	void GLShader::SetUniform1i(std::string_view name, int value)
	{
		const int location = GetUniformLocation(name);
		if (location != -1)
			GLCall(glUniform1i(location, value));
	}

	void GLShader::SetUniform4f(std::string_view name, float v0, float v1, float v2, float v3)
	{
		const int location = GetUniformLocation(name);
		if (location != -1)
			GLCall(glUniform4f(location, v0, v1, v2, v3));
	}

	void GLShader::SetUniformMat4f(std::string_view name, const glm::mat4& matrix) {
		const int location = GetUniformLocation(name);
		if (location != -1)
			GLCall(glUniformMatrix4fv(location, 1, GL_FALSE, &matrix[0][0]));
	}

	void GLShader::SetUniformVec3f(std::string_view name, const glm::vec3& vec)
	{
		const int location = GetUniformLocation(name);
		if (location != -1)
			GLCall(glUniform3fv(location, 1, &vec.x));
	}

	ShaderSources GLShader::ParseShader(const std::string& source)
	{
		std::istringstream src{ source };
		
		enum class ShaderType
		{
			none = -1, vertex = 0, fragment = 1
		};

		std::string line;
		std::stringstream ss[2];
		ShaderType type = ShaderType::none;
		while (std::getline(src, line)) {
			if (line.find("#shader") != std::string::npos) {
				if (line.find("vertex") != std::string::npos) {
					type = ShaderType::vertex;
				}
				else if (line.find("fragment") != std::string::npos) {
					type = ShaderType::fragment;
				}
			}
			else if (type != ShaderType::none) {
				ss[static_cast<int>(type)] << line << "\n";
			}
		}

		return { ss[0].str(), ss[1].str() };
	}

	ShaderSources GLShader::ParseShader()
	{
		std::ifstream file(m_Path);
		if (!file.is_open()) {
			ACFT_LOG_ERROR("Failed to open shader file!");
		}

		enum class ShaderType
		{
			none = -1, vertex = 0, fragment = 1
		};

		std::string line;
		std::stringstream ss[2];
		ShaderType type = ShaderType::none;
		while (std::getline(file, line)) {
			if (line.find("#shader") != std::string::npos) {
				if (line.find("vertex") != std::string::npos) {
					type = ShaderType::vertex;
				}
				else if (line.find("fragment") != std::string::npos) {
					type = ShaderType::fragment;
				}
			}
			else if (type != ShaderType::none) {
				ss[static_cast<int>(type)] << line << "\n";
			}
		}

		return { ss[0].str(), ss[1].str() };
	}

	unsigned int GLShader::CompileShader(unsigned int type, const std::string& source)
	{
		unsigned int ID = glCreateShader(type);
		if (ID == 0)
		{
			ACFT_LOG_ERROR("[GLShader] Failed to create a shader object.");
			return 0;
		}

		const char* sc = source.c_str();
		GLCall(glShaderSource(ID, 1, &sc, 0));
		GLCall(glCompileShader(ID));

		int result = GL_FALSE;
		glGetShaderiv(ID, GL_COMPILE_STATUS, &result);
		if (result != GL_TRUE)
		{
			const std::string message = GetShaderLog(ID);
			ACFT_LOG_ERROR("[GLShader] {} shader compilation failed:\n{}",
				type == GL_VERTEX_SHADER ? "Vertex" : "Fragment", message);
			glDeleteShader(ID);
			return 0;
		}

		return ID;
	}

	unsigned int GLShader::BuildProgram(const std::string& vertex_source, const std::string& fragment_source)
	{
		unsigned int program = glCreateProgram();
		if (program == 0)
		{
			ACFT_LOG_ERROR("[GLShader] Failed to create a shader program.");
			return 0;
		}

		unsigned int vertex = CompileShader(GL_VERTEX_SHADER, vertex_source);
		unsigned int fragment = CompileShader(GL_FRAGMENT_SHADER, fragment_source);
		if (vertex == 0 || fragment == 0)
		{
			if (vertex != 0)
				glDeleteShader(vertex);
			if (fragment != 0)
				glDeleteShader(fragment);
			glDeleteProgram(program);
			return 0;
		}

		glAttachShader(program, vertex);
		glAttachShader(program, fragment);
		glLinkProgram(program);

		int linked = GL_FALSE;
		glGetProgramiv(program, GL_LINK_STATUS, &linked);
		if (linked != GL_TRUE)
		{
			const std::string log = GetProgramLog(program);
			ACFT_LOG_ERROR("[GLShader] Shader program link failed:\n{}", log);
			glDeleteShader(vertex);
			glDeleteShader(fragment);
			glDeleteProgram(program);
			return 0;
		}

		// The built-in shader samples from the conventional unit 0. Set it
		// explicitly instead of relying on the driver's sampler default.
		GLint previous_program = 0;
		glGetIntegerv(GL_CURRENT_PROGRAM, &previous_program);
		glUseProgram(program);
		const int texture_location = glGetUniformLocation(program, "u_Texture");
		if (texture_location >= 0)
			glUniform1i(texture_location, 0);
		glUseProgram(static_cast<unsigned int>(previous_program));

		glDeleteShader(vertex);
		glDeleteShader(fragment);

		return program;
	}

	unsigned int GLShader::CreateShader()
	{
		ShaderSources shadersources = ParseShader();
		return BuildProgram(shadersources.vertex, shadersources.fragment);
	}

	unsigned int GLShader::CreateBasicShader()
	{
		static std::string basic_src = R"(
			#shader vertex
			#version 420 core

			layout(location = 0) in vec4 position;
			layout(location = 1) in vec2 texture_uv;

			out vec2 v_TexCoord;

			uniform mat4 mvp;

			void main()
			{
				gl_Position = mvp * position;
				v_TexCoord = texture_uv;
			}


			#shader fragment
			#version 420 core

			layout(location = 0) out vec4 color;

			in vec2 v_TexCoord;

			uniform sampler2D u_Texture;

			void main()
			{
				color = texture(u_Texture, v_TexCoord);
			}
		)";
		
		ShaderSources shadersources = ParseShader(basic_src);
		return BuildProgram(shadersources.vertex, shadersources.fragment);
	}

	int GLShader::GetUniformLocation(std::string_view name) const
	{	
		if (m_Identifier == 0)
			return -1;

		const std::string key{ name };
		if (auto it = m_UniformLocationCache.find(key);
			it != m_UniformLocationCache.end())
			return it->second;

		const int location = glGetUniformLocation(m_Identifier, key.c_str());
		if (location == -1)
			ACFT_GL_LOG_WARN("Uniform '{}' doesn't exist.", name);

		m_UniformLocationCache.emplace(key, location);
		return location;
	}

	RenderObjectIdentifier GLShader::GetIdentifier()
	{
		return m_Identifier;
	}
}
