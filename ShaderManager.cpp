#include "ShaderManager.h"
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include "../Projects/7-1_FinalProjectMilestones/ShaderManager.h"

ShaderManager::ShaderManager(const char* vertexPath, const char* fragmentPath) {
    m_programID = LoadShaders(vertexPath, fragmentPath);
}

GLuint ShaderManager::LoadShaders(const char* vertex_file_path, const char* fragment_file_path) {
    auto compileShader = [](const char* path, GLenum type) -> GLuint {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "ERROR: Could not open shader file: " << path << std::endl;
            return 0;
        }

        std::string code((std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>());
        const char* source = code.c_str();

        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetShaderInfoLog(shader, 512, nullptr, infoLog);
            std::cerr << "Shader compile error (" << path << "): " << infoLog << std::endl;
            glDeleteShader(shader);
            return 0;
        }
        return shader;
        };

    GLuint vertexShader = compileShader(vertex_file_path, GL_VERTEX_SHADER);
    GLuint fragmentShader = compileShader(fragment_file_path, GL_FRAGMENT_SHADER);

    if (vertexShader == 0 || fragmentShader == 0) {
        std::cerr << "ERROR: Shader compilation failed, program not created.\n";
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Program linking failed: " << infoLog << std::endl;
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

// --- Uniform setters ---
void ShaderManager::setBool(const std::string& name, bool value) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform1i(loc, (int)value);
}

void ShaderManager::setInt(const std::string& name, int value) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform1i(loc, value);
}

void ShaderManager::setFloat(const std::string& name, float value) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform1f(loc, value);
}

void ShaderManager::setVec2Value(const std::string& name, const glm::vec2& value) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform2fv(loc, 1, &value[0]);
}

void ShaderManager::setVec3Value(const std::string& name, const glm::vec3& value) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform3fv(loc, 1, &value[0]);
}

void ShaderManager::setVec4Value(const std::string& name, const glm::vec4& value) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform4fv(loc, 1, &value[0]);
}

void ShaderManager::setMat4Value(const std::string& name, const glm::mat4& mat) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, &mat[0][0]);
}

void ShaderManager::setSampler2DValue(const std::string& name, int slot) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc != -1) glUniform1i(loc, slot);
}


