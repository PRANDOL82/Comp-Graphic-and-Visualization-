#include "SceneManager.h"
#include "ShaderManager.h"
#include "ShapeMeshes.h"
#include "camera.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <fstream>
#include <iostream>
#include <filesystem>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>

extern Camera* g_pCamera;

namespace {
    const char* g_ModelName = "model";
    const char* g_ColorValueName = "objectColor";
    const char* g_TextureValueName = "objectTexture";
    const char* g_UseTextureName = "bUseTexture";
    const char* g_UseLightingName = "bUseLighting";
}

SceneManager::SceneManager(ShaderManager* pShaderManager) {
    m_pShaderManager = pShaderManager;
    m_basicMeshes = new ShapeMeshes();
}

SceneManager::~SceneManager() {
    m_pShaderManager = NULL;
    delete m_basicMeshes;
    m_basicMeshes = NULL;
}

bool SceneManager::CreateGLTexture(const char* filename, std::string tag) {
    int width = 0, height = 0, colorChannels = 0;
    GLuint textureID = 0;

    std::cout << "Trying to load: " << filename << std::endl;
    std::cout << "Resolved path: " << std::filesystem::absolute(filename) << std::endl;

    stbi_set_flip_vertically_on_load(true);
    unsigned char* image = stbi_load(filename, &width, &height, &colorChannels, 0);

    if (!image) {
        std::cerr << "Failed to load image: " << filename << std::endl;
        std::cerr << "STB failure reason: " << stbi_failure_reason() << std::endl;
        return false;
    }

    std::cout << "Successfully loaded image: " << filename
        << ", width: " << width
        << ", height: " << height
        << ", channels: " << colorChannels << std::endl;

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (colorChannels == 3)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
    else if (colorChannels == 4)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
    else {
        std::cout << "Unsupported image format with " << colorChannels << " channels.\n";
        stbi_image_free(image);
        return false;
    }

    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(image);
    glBindTexture(GL_TEXTURE_2D, 0);

    m_textureIDs[m_loadedTextures].ID = textureID;
    m_textureIDs[m_loadedTextures].tag = tag;
    m_loadedTextures++;

    return true;
}


void SceneManager::BindGLTextures() {
    for (int i = 0; i < m_loadedTextures; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
    }
}

void SceneManager::DestroyGLTextures() {
    for (int i = 0; i < m_loadedTextures; i++) {
        glDeleteTextures(1, &m_textureIDs[i].ID);
    }
}

int SceneManager::FindTextureID(std::string tag) {
    for (int i = 0; i < m_loadedTextures; i++) {
        if (m_textureIDs[i].tag == tag)
            return m_textureIDs[i].ID;
    }
    return -1;
}

int SceneManager::FindTextureSlot(std::string tag) {
    for (int i = 0; i < m_loadedTextures; i++) {
        if (m_textureIDs[i].tag == tag)
            return i;
    }
    return -1;
}

bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material) {
    for (const auto& mat : m_objectMaterials) {
        if (mat.tag == tag) {
            material = mat;
            return true;
        }
    }
    return false;
}

void SceneManager::SetTransformations(glm::vec3 scaleXYZ, float Xrot, float Yrot, float Zrot, glm::vec3 positionXYZ) {
    glm::mat4 scale = glm::scale(scaleXYZ);
    glm::mat4 rotX = glm::rotate(glm::radians(Xrot), glm::vec3(1, 0, 0));
    glm::mat4 rotY = glm::rotate(glm::radians(Yrot), glm::vec3(0, 1, 0));
    glm::mat4 rotZ = glm::rotate(glm::radians(Zrot), glm::vec3(0, 0, 1));
    glm::mat4 translate = glm::translate(positionXYZ);

    glm::mat4 modelView = translate * rotX * rotY * rotZ * scale;

    if (m_pShaderManager)
        m_pShaderManager->setMat4Value(g_ModelName, modelView);
}

void SceneManager::SetShaderColor(float r, float g, float b, float a) {
    glm::vec4 color(r, g, b, a);
    if (m_pShaderManager) {
        m_pShaderManager->setInt(g_UseTextureName, false);
        m_pShaderManager->setVec4Value(g_ColorValueName, color);
    }
}

void SceneManager::SetShaderTexture(std::string tag) {
    if (m_pShaderManager) {
        // Correctly set the boolean uniform
        m_pShaderManager->setBool(g_UseTextureName, true);

        // Find the texture slot for this tag
        int slot = FindTextureSlot(tag);

        // Bind the texture to that slot
        GLuint texID = FindTextureID(tag);
        if (texID != -1) {
            glActiveTexture(GL_TEXTURE0 + slot);
            glBindTexture(GL_TEXTURE_2D, texID);
        }

        // Tell the shader which slot to use for objectTexture
        m_pShaderManager->setSampler2DValue(g_TextureValueName, slot);
    }
}


void SceneManager::SetShaderOverlayTexture(std::string tag) {
    if (m_pShaderManager) {
        // Set the boolean uniform properly
        m_pShaderManager->setBool("bUseOverlay", true);

        // Find the texture slot for this tag
        int slot = FindTextureSlot(tag);

        // Bind the texture to that slot
        GLuint texID = FindTextureID(tag);
        if (texID != -1) {
            glActiveTexture(GL_TEXTURE0 + slot);
            glBindTexture(GL_TEXTURE_2D, texID);
        }

        // Tell the shader which slot to use
        m_pShaderManager->setSampler2DValue("overlayTexture", slot);
    }
}


void SceneManager::SetTextureUVScale(float u, float v) {
    if (m_pShaderManager)
        m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
}

void SceneManager::SetShaderMaterial(std::string tag) {
    OBJECT_MATERIAL mat;
    if (FindMaterial(tag, mat)) {
        m_pShaderManager->setVec3Value("material.ambientColor", mat.ambientColor);
        m_pShaderManager->setFloat("material.ambientStrength", mat.ambientStrength);
        m_pShaderManager->setVec3Value("material.diffuseColor", mat.diffuseColor);
        m_pShaderManager->setVec3Value("material.specularColor", mat.specularColor);
        m_pShaderManager->setFloat("material.shininess", mat.shininess);
    }
}

/*** Added definitions below ***/

void SceneManager::PrepareScene() {
    // Load required meshes
    m_basicMeshes->LoadPlaneMesh();
    m_basicMeshes->LoadCylinderMesh();
    m_basicMeshes->LoadSphereMesh();
    m_basicMeshes->LoadBoxMesh();   // optional
    m_basicMeshes->LoadConeMesh();  // optional

    // Load textures with clean paths relative to working directory
    // Adjust if your exe working directory differs (use std::filesystem print above to confirm)
    CreateGLTexture("Textures/Wood2.png", "wood");
    CreateGLTexture("Textures/leaves1.png", "leaves");
    CreateGLTexture("Textures/Flowers.png", "flowers");


    // Bind all loaded textures
    BindGLTextures();

    std::cout << "Textures loaded and bound successfully.\n";
}

void SceneManager::RenderScene() {
    if (m_pShaderManager) {
        m_pShaderManager->use();
        // Setup lighting once per frame
        SetupLighting(*m_pShaderManager, g_pCamera->Position);
    }

    glm::vec3 scaleXYZ;
    float XrotationDegrees = 0.0f;
    float YrotationDegrees = 0.0f;
    float ZrotationDegrees = 0.0f;
    glm::vec3 positionXYZ;

    // --- Ground plane ---
    scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);
    positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderTexture("wood");                // use wood texture
    SetTextureUVScale(4.0f, 4.0f);           // tile texture
    m_basicMeshes->DrawPlaneMesh();

    // --- Trees ---
    RenderTree(glm::vec3(0.0f, 0.0f, 0.0f));    // center tree
    RenderTree(glm::vec3(5.0f, 0.0f, -3.0f));   // offset tree
    RenderTree(glm::vec3(-4.0f, 0.0f, 2.0f));   // another offset tree

    // --- Cleanup overlay flag ---
    if (m_pShaderManager) {
        m_pShaderManager->setBool("bUseOverlay", false);
    }
}



void SceneManager::RenderTree(glm::vec3 positionXYZ) {
    if (m_pShaderManager) {
        m_pShaderManager->use();
    }

    glm::vec3 scaleXYZ;
    float XrotationDegrees = 0.0f;
    float YrotationDegrees = 0.0f;
    float ZrotationDegrees = 0.0f;

    // --- Trunk with tiled wood texture ---
    scaleXYZ = glm::vec3(0.2f, 2.0f, 0.2f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderTexture("wood");
    SetTextureUVScale(1.0f, 2.5f);
    m_basicMeshes->DrawCylinderMesh();

    // --- Main foliage with leaves texture ---
    scaleXYZ = glm::vec3(1.0f);
    glm::vec3 foliagePos = positionXYZ + glm::vec3(0.0f, 2.0f, 0.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, foliagePos);
    SetShaderTexture("leaves");
    SetTextureUVScale(2.0f, 2.0f);
    m_basicMeshes->DrawSphereMesh();

    // --- Overlay pass with flowers ---
    glDepthMask(GL_FALSE); // allow overlay to draw on top
    SetShaderOverlayTexture("flowers");
    SetTextureUVScale(2.0f, 2.0f); // match foliage UV scale
    m_basicMeshes->DrawHemisphereMesh();
    glDepthMask(GL_TRUE); // restore depth writes

    // --- Extra foliage spheres ---
    glm::vec3 offsets[] = {
        glm::vec3(0.4f, 2.6f, 0.0f),
        glm::vec3(-0.4f, 2.6f, 0.0f),
        glm::vec3(0.0f, 2.6f, 0.4f),
        glm::vec3(0.0f, 2.6f, -0.4f),
        glm::vec3(0.3f, 2.9f, 0.3f),
        glm::vec3(-0.3f, 2.9f, -0.3f)
    };

    for (auto& offset : offsets) {
        scaleXYZ = glm::vec3(0.7f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ + offset);
        SetShaderTexture("leaves");
        SetTextureUVScale(2.0f, 2.0f);
        m_basicMeshes->DrawSphereMesh();

        // Overlay pass for each extra foliage sphere
        glDepthMask(GL_FALSE);
        SetShaderOverlayTexture("flowers");
        SetTextureUVScale(2.0f, 2.0f);
        m_basicMeshes->DrawHemisphereMesh();
        glDepthMask(GL_TRUE);
    }
}


void SceneManager::SetupLighting(ShaderManager& shader, const glm::vec3& cameraPos)
{
    shader.use();

    // --- Light source position ---
    glm::vec3 lightPos(1.2f, 1.0f, 2.0f);
    shader.setVec3Value("lightPos", lightPos);

    // --- Viewer position (for specular highlights) ---
    shader.setVec3Value("viewPos", cameraPos);

    // --- Ambient light (soft base illumination) ---
    shader.setVec3Value("lightAmbient", glm::vec3(0.2f, 0.2f, 0.2f));

    // --- Diffuse light (directional shading) ---
    shader.setVec3Value("lightDiffuse", glm::vec3(0.5f, 0.5f, 0.5f));

    // --- Specular light (shiny highlights) ---
    shader.setVec3Value("lightSpecular", glm::vec3(1.0f, 1.0f, 1.0f));
}

void SceneManager::RenderScene(ShaderManager& shader)
{
    // Activate shader
    shader.use();

    // --- Update lighting each frame ---
    SetupLighting(shader, g_pCamera->Position);

    // --- Example: draw a textured plane ---
    shader.setBool("bUseTexture", true);
    shader.setBool("bUseOverlay", false);
    shader.setVec4Value("objectColor", glm::vec4(1.0f)); // fallback if no texture

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, GetTextureID("wood")); // your texture tag
    shader.setInt("objectTexture", 0);

    // Bind VAO for plane and draw
    glBindVertexArray(m_planeVAO);
    glDrawElements(GL_TRIANGLES, m_planeIndexCount, GL_UNSIGNED_INT, 0);

    // --- Example: draw a complex object with overlay ---
    shader.setBool("bUseTexture", true);
    shader.setBool("bUseOverlay", true);
    shader.setVec4Value("objectColor", glm::vec4(0.8f, 0.3f, 0.3f, 1.0f));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, GetTextureID("leaves"));
    shader.setInt("objectTexture", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, GetTextureID("flowers"));
    shader.setInt("overlayTexture", 1);

    glBindVertexArray(m_complexVAO);
    glDrawElements(GL_TRIANGLES, m_complexIndexCount, GL_UNSIGNED_INT, 0);

    // --- Cleanup ---
    glBindVertexArray(0);
    glUseProgram(0);
}

GLuint SceneManager::GetTextureID(const std::string& tag) const
{
    for (int i = 0; i < m_loadedTextures; ++i)
    {
        if (m_textureIDs[i].tag == tag)
        {
            return m_textureIDs[i].ID;
        }
    }

    // If not found, return 0 (no texture bound)
    std::cerr << "Warning: Texture tag '" << tag << "' not found.\n";
    return 0;
}

