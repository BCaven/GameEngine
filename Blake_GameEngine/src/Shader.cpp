#include "Shader.h"

Shader::Shader(std::string filePath, unsigned int pipelineComponents)
{
	logger = spdlog::get("shader");
	if (!logger)
	{
		logger = spdlog::stdout_color_mt("shader");
	}
	loadShaders(filePath, pipelineComponents);
}

Shader::~Shader()
{
	glDeleteProgram(programID);
}

bool Shader::loadShader(std::string shaderFile, GLuint shader)
{
	std::string shaderSource = "";
	if (!helper::loadFile(shaderFile, shaderSource))
	{
		logger->warn("Failed to load shader file: \n{}", shaderFile);
		return false;
	}
	logger->info("Loaded shader: \n{}", shaderSource);
	const char* shaderChar = shaderSource.c_str();
	glShaderSource(shader, 1, &shaderChar, NULL);
	glCompileShader(shader);

	int success;
	char infoLog[512];
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(shader, 512, NULL, infoLog);
		logger->error("shader compilation failed: {}", infoLog);
		return false;
	}
	return true;
}

void Shader::loadShaders(std::string shaderName, unsigned int pipelineComponents)
{
	programID = glCreateProgram();

	// TODO: better way for searching for shaders
	// I like the naming convention but we will need to check for geo and tessl shaders later
	if (pipelineComponents & ShaderTypes::VERT)
	{
		logger->info("Adding vertex shader");
		vert = glCreateShader(GL_VERTEX_SHADER);
		std::string vertShaderFile = shaderName + ".vert";
		loadShader(vertShaderFile, vert);
		glAttachShader(programID, vert);
	}

	if (pipelineComponents & ShaderTypes::FRAG)
	{
		logger->info("Adding fragment shader");
		frag = glCreateShader(GL_FRAGMENT_SHADER);
		std::string fragShaderFile = shaderName + ".frag";
		loadShader(fragShaderFile, frag);
		glAttachShader(programID, frag);

	}

	if (pipelineComponents & ShaderTypes::COMPUTE)
	{
		logger->info("Adding compute shader");
		compute = glCreateShader(GL_COMPUTE_SHADER);
		std::string computeShaderFile = shaderName + ".comp";
		loadShader(computeShaderFile, compute);
		glAttachShader(programID, compute);
	}

	logger->info("Linking shaders to program: {}", programID);
	glLinkProgram(programID);

	int success;
	char infoLog[512];
	glGetProgramiv(programID, GL_LINK_STATUS, &success);
	if (!success)
	{
		glGetProgramInfoLog(programID, 512, NULL, infoLog);
		logger->error("Shader program linking failed: {}", infoLog);
		// error macro
	}
	if (pipelineComponents & ShaderTypes::VERT)
	{
		glDeleteShader(vert);
	}
	if (pipelineComponents & ShaderTypes::FRAG)
	{
		glDeleteShader(frag);
	}
	if (pipelineComponents & ShaderTypes::COMPUTE)
	{
		glDeleteShader(compute);
	}
	glUseProgram(0);
}

void Shader::Use()
{
	glUseProgram(programID);
}

void Shader::initShader()
{
	logger->warn("This function has not been written");
}

GLuint Shader::checkInput(std::string name)
{
	auto val = nameIndexMap.find(name);
	if (val == nameIndexMap.end())
	{
		return AddInput(name);
	}
	return val->second;
}


GLuint Shader::AddInput(std::string name)
{
	GLuint location = glGetUniformLocation(programID, name.c_str());
	logger->info("Generated location {} for {} using program {}", location, name, programID);
	nameIndexMap[name] = location;

	// in a perfect world, these would auto-update
	//inputs.push_back({ location, value });
	return location;
}

GLuint Shader::FindSSBO(std::string name)
{
	auto val = SSBOList.find(name);
	if (val == SSBOList.end())
	{
		// no data has been bound here.
		logger->info("Adding binding for SSBO: {}", name);
		auto blockIndex = glGetProgramResourceIndex(programID, GL_SHADER_STORAGE_BLOCK, name.c_str());

		if (blockIndex == GL_INVALID_INDEX) {
			logger->error("SSBO block not found or inactive: {}", name);
			return GL_INVALID_INDEX;
		}

		GLint maxBindings = 0;
		glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &maxBindings);

		if (nextSSBOBinding >= static_cast<GLuint>(maxBindings)) {
			logger->error("Exceeded available SSBO binding points");
			return GL_INVALID_INDEX;
		}

		glShaderStorageBlockBinding(programID, blockIndex, nextSSBOBinding);
		SSBOBindings[name] = nextSSBOBinding;
		nextSSBOBinding += 1;
		// no data bound yet
		SSBOList[name] = GL_INVALID_INDEX;
	}
	return SSBOBindings[name];
}

template <typename T>
void Shader::LoadSSBO(std::string name, std::vector<T> data)
{
	if (data.size() == 0)
	{
		logger->error("Tried to load no data to {}", name);
		return;
	}
	auto location = FindSSBO(name);

	if (location == GL_INVALID_INDEX)
	{
		logger->error("No location for SSBO: {}", name);
		return;
	}
	GLuint buffer = GL_INVALID_INDEX;

	glCreateBuffers(1, &buffer);
	glNamedBufferStorage(buffer, static_cast<GLsizeiptr>(data.size() * sizeof(T)), data.data(), 0);
	SSBOList[name] = buffer;

	// automatically bind the SSBO as well
	BindSSBO(name);
}

template void Shader::LoadSSBO<glm::vec4>(
    std::string, std::vector<glm::vec4>);
template void Shader::LoadSSBO<uint32_t>(
    std::string, std::vector<uint32_t>);
template void Shader::LoadSSBO<glm::uvec4>(
    std::string, std::vector<glm::uvec4>);

void Shader::BindSSBO(std::string name)
{
	// check SSBOList first
	auto val = SSBOList.find(name);
	if (val == SSBOList.end())
	{
		// no data has been bound here.
		logger->warn("Tried to bind to SSBO named {} but no data has been found under that name", name);
		return;
	}
	auto location = FindSSBO(name);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, location, SSBOList[name]);
	
}

void Shader::DeleteSSBO(std::string name)
{

}

template <typename T>
void Shader::SetInput(std::string name, T value)
{
	logger->warn("This type is not supported!");
}
template<>
void Shader::SetInput<bool>(std::string name, bool value)
{
	GLuint location = checkInput(name);
	glUniform1i(location, value);
}

template <>
void Shader::SetInput<int>(std::string name, int value)
{
	GLuint location = checkInput(name);
	glUniform1i(location, value);
}
template <>
void Shader::SetInput<float>(std::string name, float value)
{
	GLuint location = checkInput(name);
	glUniform1f(location, value);
}
template <>
void Shader::SetInput<glm::vec2>(std::string name, glm::vec2 value)
{
	GLuint location = checkInput(name);
	glUniform2fv(location, 1, glm::value_ptr(value));
}
template <>
void Shader::SetInput<glm::vec3>(std::string name, glm::vec3 value)
{
	GLuint location = checkInput(name);
	glUniform3fv(location, 1, glm::value_ptr(value));
}
template <>
void Shader::SetInput<glm::vec4>(std::string name, glm::vec4 value)
{
	GLuint location = checkInput(name);
	glUniform4fv(location, 1, glm::value_ptr(value));
}
template <>
void Shader::SetInput<glm::mat4>(std::string name, glm::mat4 value)
{
	GLuint location = checkInput(name);
	glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
}

