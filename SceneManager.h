///////////////////////////////////////////////////////////////////////////////
// scenemanager.h
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "ShaderManager.h"
#include "ShapeMeshes.h"
#include <filesystem>
#include <string>
#include <vector>
#include <glm/glm.hpp>       // for vec2, vec3, vec4, mat4
#include <GL/glew.h>         // for OpenGL types like GLuint

/***********************************************************
 *  SceneManager
 *
 *  This class contains the code for preparing and rendering
 *  3D scenes, including the shader settings.
 ***********************************************************/
class SceneManager
{
public:
    // constructor
    SceneManager(ShaderManager* pShaderManager);
    // destructor
    ~SceneManager();

    // --- Texture info struct ---
    struct TEXTURE_INFO
    {
        std::string tag;   // user-friendly name for texture
        uint32_t ID;       // OpenGL texture ID
    };

    // --- Material info struct ---
    struct OBJECT_MATERIAL
    {
        float ambientStrength;
        glm::vec3 ambientColor;
        glm::vec3 diffuseColor;
        glm::vec3 specularColor;
        float shininess;
        std::string tag;   // user-friendly name for material
    };

private:
    // pointer to shader manager object
    ShaderManager* m_pShaderManager;
    // pointer to basic shapes object
    ShapeMeshes* m_basicMeshes;
    // total number of loaded textures
    int m_loadedTextures;
    // loaded textures info (fixed-size array for up to 16 textures)
    TEXTURE_INFO m_textureIDs[16];
    // defined object materials
    std::vector<OBJECT_MATERIAL> m_objectMaterials;

    // --- Geometry data for rendering ---
    GLuint m_planeVAO;           // VAO for ground plane
    GLuint m_complexVAO;         // VAO for complex object
    int m_planeIndexCount;       // index count for ground plane
    int m_complexIndexCount;     // index count for complex object

    // --- Internal helper methods ---
    bool CreateGLTexture(const char* filename, std::string tag); // load texture images
    void BindGLTextures();                                       // bind loaded textures
    void DestroyGLTextures();                                    // free loaded textures
    int FindTextureID(std::string tag);                          // find texture by tag
    int FindTextureSlot(std::string tag);                        // find texture slot by tag
    bool FindMaterial(std::string tag, OBJECT_MATERIAL& material); // find material by tag

    // set transformation values into shader
    void SetTransformations(
        glm::vec3 scaleXYZ,
        float XrotationDegrees,
        float YrotationDegrees,
        float ZrotationDegrees,
        glm::vec3 positionXYZ);

    // set color values into shader
    void SetShaderColor(
        float redColorValue,
        float greenColorValue,
        float blueColorValue,
        float alphaValue);

    // set texture data into shader
    void SetShaderTexture(std::string textureTag);

    // set overlay texture data into shader
    void SetShaderOverlayTexture(std::string textureTag);

    // set UV scale for texture mapping
    void SetTextureUVScale(float u, float v);

    // set object material into shader
    void SetShaderMaterial(std::string materialTag);

public:
    // --- Scene preparation and rendering ---
    void PrepareScene();                          // load meshes and textures
    void RenderScene();                           // render default scene (trees, ground)
    void RenderTree(glm::vec3 positionXYZ);       // render a tree at given position

    // --- Extended rendering methods ---
    void RenderScene(ShaderManager& shader);      // render scene with custom shader
    void SetupLighting(ShaderManager& shader, const glm::vec3& cameraPos); // setup lighting
    GLuint GetTextureID(const std::string& tag) const; // retrieve texture ID by tag

};
