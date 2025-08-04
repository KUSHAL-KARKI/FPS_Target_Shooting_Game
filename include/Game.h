// include/Game.h
#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <string>
#include <memory> // For std::unique_ptr

// Forward declarations
class Target; // Declared in Target.h

// Game Mode enumeration
enum GameMode {
    CLASSIC,     // Original mode - hit all targets
    TIME_ATTACK  // Hit as many targets as possible in 60 seconds  
};

// Game settings structure
struct GameSettings {
    GameMode currentMode = CLASSIC;
    int maxTargetsOnScreen = 5;
    float targetSpawnRate = 2.0f;  // seconds between spawns
    float lastTargetSpawn = 0.0f;
    
    // Classic mode settings
    int targetGoal = 15;           // Number of targets to hit in classic mode
    float gameTimeLimit = 30.0f;   // Time limit for classic mode
    
    // Time attack settings
    float timeAttackDuration = 15.0f; // Duration for time attack mode
};

// Simple Camera class (could be moved to its own header for larger projects)
enum Camera_Movement
{
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT
};

const float YAW = -90.0f;
const float PITCH = 0.0f;
const float SPEED = 5.0f;
const float SENSITIVITY = 0.1f;
const float ZOOM = 45.0f;

class Camera
{
public:
    // Camera Attributes
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;
    // Euler Angles
    float Yaw;
    float Pitch;
    // Camera options
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = YAW, float pitch = PITCH) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    glm::mat4 GetViewMatrix()
    {
        return glm::lookAt(Position, Position + Front, Up);
    }

    void ProcessKeyboard(Camera_Movement direction, float deltaTime)
    {
        float velocity = MovementSpeed * deltaTime;

      // Calculate horizontal forward direction (ignore Y component)
    glm::vec3 horizontalFront = glm::normalize(glm::vec3(Front.x, 0.0f, Front.z));
    glm::vec3 horizontalRight = glm::normalize(glm::cross(horizontalFront, WorldUp));
    
    if (direction == FORWARD)
        Position += horizontalFront * velocity;
    if (direction == BACKWARD)
        Position -= horizontalFront * velocity;
    if (direction == LEFT)
        Position -= horizontalRight * velocity;
    if (direction == RIGHT)
        Position += horizontalRight * velocity;

        // Keep camera on XZ plane for simplicity in FPS (optional)
        // Position.y = 0.0f;
    }

    void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true)
    {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw += xoffset;
        Pitch += yoffset;

        if (constrainPitch)
        {
            if (Pitch > 89.0f)
                Pitch = 89.0f;
            if (Pitch < -89.0f)
                Pitch = -89.0f;
        }

        updateCameraVectors();
    }

private:
    void updateCameraVectors()
    {
        // Calculate the new Front vector
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
        // Also re-calculate the Right and Up vector
        Right = glm::normalize(glm::cross(Front, WorldUp)); // Normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
        Up = glm::normalize(glm::cross(Right, Front));
    }
};

// Simple Shader class
class Shader
{
public:
    unsigned int ID;

    Shader(const char *vertexPath, const char *fragmentPath);
    void use() const; // <--- ADDED 'const' HERE
    void setMat4(const std::string &name, const glm::mat4 &mat) const;
    void setVec3(const std::string &name, const glm::vec3 &value) const;
    void setFloat(const std::string &name, float value) const;

private:
    void checkCompileErrors(unsigned int shader, std::string type);
};

class Game
{
public:
    Game();
    ~Game();

    void run();

private:
    GLFWwindow *window;
    Camera camera;

    float lastFrame;
    float deltaTime;

    bool firstMouse;
    float lastX;
    float lastY;

    int score;
    int totalTargets;
    bool gameCompleted;
    bool waitingForRestart;

    float gameTimer;     // Total game time (60 seconds)
    float timeRemaining; // Current time remaining

    // Game mode settings
    GameSettings gameSettings;

    // Game state
    std::vector<std::unique_ptr<Target>> targets;
    std::unique_ptr<Shader> targetShader;
    std::unique_ptr<Shader> crosshairShader;
    unsigned int crosshairVAO, crosshairVBO;

    // Wall rendering
    std::unique_ptr<Shader> wallShader;
    unsigned int wallVAO, wallVBO, wallEBO;

    // Wall boundaries
    static constexpr float WORLD_SIZE = 25.0f;
    static constexpr float WALL_HEIGHT = 5.0f;

    // Ground rendering
    std::unique_ptr<Shader> groundShader;
    unsigned int groundVAO, groundVBO, groundEBO;

    void setupGround();
    void renderGround();
    void setupCrosshair();
    void renderCrosshair();
    void initializeGLFW();
    void initializeGLAD();
    void createWindow();
    void setupCallbacks();
    void setupGameObjects();
    void gameLoop();
    void processInput();
    void update(float deltaTime);
    void render();
    void createTargets();
    void setupWalls();
    void renderWalls();
    bool checkWallCollision(const glm::vec3& position, float playerRadius = 0.5f);
    
    // Game mode methods
    void selectGameMode();
    void initializeGameMode();
    void spawnNewTarget();
    void updateGameMode(float deltaTime);
    void checkGameModeCompletion();
    void restartGame();
    void resetGameState();
    void showRestartOptions();
    void updateWindowTitle();
    glm::vec3 getDirectionalPosition(int direction, int index, int totalCount);
    
    // Callback wrappers (static functions to pass to GLFW)
    static void framebuffer_size_callback(GLFWwindow *window, int width, int height);
    static void mouse_callback(GLFWwindow *window, double xpos, double ypos);
    static void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
};