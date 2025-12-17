#ifndef SHADERMANAGER_H
#define SHADERMANAGER_H

#include <string>
#include <glm/glm.hpp>
#include <GL/glew.h>

/***********************************************************
 *  ShaderManager
 *
 *  This class manages the compilation, linking, and usage
 *  of GLSL shaders, and provides helper methods for setting
 *  uniform values.
 ***********************************************************/
class ShaderManager {
public:
    GLuint m_programID;   // OpenGL program ID

    // Constructor: compile and link shaders
    ShaderManager(const char* vertexPath, const char* fragmentPath);

    // Load shaders from file paths
    GLuint LoadShaders(const char* vertex_file_path, const char* fragment_file_path);

    // Activate the shader program
    void use() const { glUseProgram(m_programID); }

    // --- Uniform helper methods ---
    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2Value(const std::string& name, const glm::vec2& value) const;
    void setVec3Value(const std::string& name, const glm::vec3& value) const;
    void setVec4Value(const std::string& name, const glm::vec4& value) const;
    void setMat4Value(const std::string& name, const glm::mat4& mat) const;
    void setSampler2DValue(const std::string& name, int slot) const;

   
};

#endif // SHADERMANAGER_H
