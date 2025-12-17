///////////////////////////////////////////////////////////////////////////////
// viewmanager.cpp
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
// --- Globals ---
namespace
{
    const int WINDOW_WIDTH = 1000;
    const int WINDOW_HEIGHT = 800;
    const char* g_ViewName = "view";
    const char* g_ProjectionName = "projection";

    

    float gLastX = WINDOW_WIDTH / 2.0f;
    float gLastY = WINDOW_HEIGHT / 2.0f;
    bool gFirstMouse = true;

    float gDeltaTime = 0.0f;
    float gLastFrame = 0.0f;

    bool bOrthographicProjection = false;

    float moveSpeed = 5.0f; // adjustable with scroll
}

Camera* g_pCamera = nullptr;


// --- Constructor ---
ViewManager::ViewManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
    m_pWindow = NULL;
    g_pCamera = new Camera();

    // Default camera setup
    g_pCamera->Position = glm::vec3(0.0f, 5.0f, 12.0f);
    g_pCamera->Front = glm::vec3(0.0f, -0.5f, -2.0f);
    g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);
    g_pCamera->Yaw = -90.0f;
    g_pCamera->Pitch = 0.0f;
    g_pCamera->Zoom = 80.0f;
}

// --- Destructor ---
ViewManager::~ViewManager()
{
    m_pShaderManager = NULL;
    m_pWindow = NULL;
    if (g_pCamera) { delete g_pCamera; g_pCamera = NULL; }
}

// --- Create Display Window ---
GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, windowTitle, NULL, NULL);
    if (!window)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return NULL;
    }
    glfwMakeContextCurrent(window);

    // Capture mouse for FPS-style look
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Callbacks
    glfwSetCursorPosCallback(window, &ViewManager::Mouse_Position_Callback);
    glfwSetScrollCallback(window, &ViewManager::Mouse_Scroll_Callback);

    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_pWindow = window;
    return window;
}

// --- Keyboard Events ---
void ViewManager::ProcessKeyboardEvents()
{
    if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(m_pWindow, true);

    // Toggle projection
    if (glfwGetKey(m_pWindow, GLFW_KEY_P) == GLFW_PRESS) bOrthographicProjection = false;
    if (glfwGetKey(m_pWindow, GLFW_KEY_O) == GLFW_PRESS) bOrthographicProjection = true;

    float velocity = moveSpeed * gDeltaTime;

    // WASD movement
    if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS) g_pCamera->Position += g_pCamera->Front * velocity;
    if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS) g_pCamera->Position -= g_pCamera->Front * velocity;

    glm::vec3 right = glm::normalize(glm::cross(g_pCamera->Front, g_pCamera->Up));
    if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS) g_pCamera->Position -= right * velocity;
    if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS) g_pCamera->Position += right * velocity;

    // QE vertical
    if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS) g_pCamera->Position += g_pCamera->Up * velocity;
    if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS) g_pCamera->Position -= g_pCamera->Up * velocity;
}

// --- Mouse Look ---
void ViewManager::Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos)
{
    float xpos = static_cast<float>(xMousePos);
    float ypos = static_cast<float>(yMousePos);

    if (gFirstMouse) { gLastX = xpos; gLastY = ypos; gFirstMouse = false; }

    float xoffset = xpos - gLastX;
    float yoffset = gLastY - ypos;
    gLastX = xpos; gLastY = ypos;

    const float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    g_pCamera->Yaw += xoffset;
    g_pCamera->Pitch += yoffset;

    if (g_pCamera->Pitch > 89.0f) g_pCamera->Pitch = 89.0f;
    if (g_pCamera->Pitch < -89.0f) g_pCamera->Pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(g_pCamera->Yaw)) * cos(glm::radians(g_pCamera->Pitch));
    front.y = sin(glm::radians(g_pCamera->Pitch));
    front.z = sin(glm::radians(g_pCamera->Yaw)) * cos(glm::radians(g_pCamera->Pitch));
    g_pCamera->Front = glm::normalize(front);
}

// --- Mouse Scroll (movement speed) ---
void ViewManager::Mouse_Scroll_Callback(GLFWwindow* window, double xoffset, double yoffset)
{
    moveSpeed += static_cast<float>(yoffset);
    if (moveSpeed < 1.0f) moveSpeed = 1.0f;
    if (moveSpeed > 20.0f) moveSpeed = 20.0f;
}

// --- Prepare Scene View ---
void ViewManager::PrepareSceneView()
{
    glm::mat4 view;
    glm::mat4 projection;

    float currentFrame = glfwGetTime();
    gDeltaTime = currentFrame - gLastFrame;
    gLastFrame = currentFrame;

    ProcessKeyboardEvents();

    view = g_pCamera->GetViewMatrix();

    if (!bOrthographicProjection)
    {
        projection = glm::perspective(glm::radians(g_pCamera->Zoom),
            (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT,
            0.1f, 100.0f);
    }
    else
    {
        float orthoWidth = 20.0f;
        float orthoHeight = orthoWidth * (float)WINDOW_HEIGHT / (float)WINDOW_WIDTH;
        projection = glm::ortho(-orthoWidth, orthoWidth,
            -orthoHeight, orthoHeight,
            -50.0f, 50.0f);

        // Force camera to look straight at scene
        view = glm::lookAt(glm::vec3(0.0f, 5.0f, 12.0f),
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f));
    }

    if (m_pShaderManager)
    {
        m_pShaderManager->setMat4Value(g_ViewName, view);
        m_pShaderManager->setMat4Value(g_ProjectionName, projection);
        m_pShaderManager->setVec3Value("viewPos", g_pCamera->Position);
    }
}

void ViewManager::AttachShaderManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
}
