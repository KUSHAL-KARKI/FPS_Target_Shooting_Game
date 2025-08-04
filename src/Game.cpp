// src/Game.cpp
#include "Game.h"
#include "Target.h" // Include Target.h to use the Target class
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip> // For std::setprecision
#include <random> // For random target positions
#include <thread> // For std::this_thread::sleep_for
#include <chrono> // For std::chrono::seconds

// Window dimensions
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Initialize static members for callbacks
// A pointer to the current Game instance, used for GLFW callbacks.
// This is a common pattern to access class members from C-style callbacks.
Game *currentRunningGame = nullptr;

// --- Helper Functions for Shader Class ---
Shader::Shader(const char *vertexPath, const char *fragmentPath)
{
    // 1. retrieve the vertex/fragment source code from filePath
    std::string vertexCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;
    // ensure ifstream objects can throw exceptions:
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try
    {
        // open files
        vShaderFile.open(vertexPath);
        fShaderFile.open(fragmentPath);
        std::stringstream vShaderStream, fShaderStream;
        // read file's buffer contents into streams
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        // close file handlers
        vShaderFile.close();
        fShaderFile.close();
        // convert stream into string
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
    }
    catch (std::ifstream::failure &e)
    {
        std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ: " << e.what() << std::endl;
    }
    const char *vShaderCode = vertexCode.c_str();
    const char *fShaderCode = fragmentCode.c_str();

    // 2. compile shaders
    unsigned int vertex, fragment;
    int success;
    char infoLog[512];

    // vertex shader
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");

    // fragment Shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");

    // shader Program
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");

    // delete the shaders as they're linked into our program now and no longer necessary
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

void Shader::use() const
{
    glUseProgram(ID);
}

void Shader::setMat4(const std::string &name, const glm::mat4 &mat) const
{
    glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
}

void Shader::setVec3(const std::string &name, const glm::vec3 &value) const
{
    glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(value));
}

void Shader::setFloat(const std::string &name, float value) const
{
    glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
}

void Shader::checkCompileErrors(unsigned int shader, std::string type)
{
    int success;
    char infoLog[1024];
    if (type != "PROGRAM")
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n"
                      << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
    else
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n"
                      << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
}

// --- Game Class Implementation ---
// Update the constructor:
Game::Game() : camera(glm::vec3(0.0f, 0.0f, 3.0f)),
               firstMouse(true),
               lastX(SCR_WIDTH / 2.0f),
               lastY(SCR_HEIGHT / 2.0f),
               lastFrame(0.0f),
               deltaTime(0.0f),
               score(0),
               totalTargets(10),
               gameCompleted(false),
               waitingForRestart(false),
               gameTimer(60.0f), // Add this line
               timeRemaining(60.0f)
{ // Add this line

    currentRunningGame = this;

    // Select game mode first, before creating window
    selectGameMode();

    initializeGLFW();
    createWindow();
    initializeGLAD();
    setupCallbacks();
    setupGameObjects();

    glEnable(GL_DEPTH_TEST);

    std::cout << "\n=== FPS TARGET GAME READY ===" << std::endl;
    std::cout << "Controls: WASD to move, Mouse to look, Left Click to shoot" << std::endl;
    std::cout << "Press TAB to toggle mouse cursor" << std::endl;
    std::cout << "Press R to restart, N for new mode selection" << std::endl;
    std::cout << "You have " << gameTimer << " seconds to destroy all targets!" << std::endl;
    std::cout << "Score: " << score << " / " << totalTargets << std::endl;
    std::cout << "Good luck!" << std::endl;
}
Game::~Game()
{
    glDeleteVertexArrays(1, &crosshairVAO);
    glDeleteBuffers(1, &crosshairVBO);

    glDeleteVertexArrays(1, &groundVAO);
    glDeleteBuffers(1, &groundVBO);
    glDeleteBuffers(1, &groundEBO);

    glDeleteVertexArrays(1, &wallVAO);
    glDeleteBuffers(1, &wallVBO);
    glDeleteBuffers(1, &wallEBO);

    glfwTerminate();
}

void Game::run()
{
    gameLoop();
}

void Game::initializeGLFW()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
}

void Game::createWindow()
{
    window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "FPS Target Game", NULL, NULL);
    if (window == NULL)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        exit(-1);
    }
    glfwMakeContextCurrent(window);
}

void Game::initializeGLAD()
{
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        exit(-1);
    }
}

void Game::setupCallbacks()
{
    // Set user pointer to 'this' Game instance for callbacks
    glfwSetWindowUserPointer(window, this);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Game::setupGameObjects()
{
    targetShader = std::make_unique<Shader>("shaders/target.vert", "shaders/target.frag");
    crosshairShader = std::make_unique<Shader>("shaders/crosshair.vert", "shaders/crosshair.frag");
    groundShader = std::make_unique<Shader>("shaders/ground.vert", "shaders/ground.frag");
    wallShader = std::make_unique<Shader>("shaders/wall.vert", "shaders/wall.frag");
    setupCrosshair();
    setupGround();
    setupWalls();
    createTargets();
}

void Game::selectGameMode()
{
    std::cout << "\n=== SELECT GAME MODE ===" << std::endl;
    std::cout << "1. CLASSIC - Hit 10 targets in 60 seconds" << std::endl;
    std::cout << "2. TIME ATTACK - Hit as many targets as possible in 60 seconds" << std::endl;
    std::cout << "Enter mode (1-2): ";

    int choice = 0;
    std::string input;
    
    // Get user input
    while (choice < 1 || choice > 2)
    {
        std::getline(std::cin, input);
        
        try {
            choice = std::stoi(input);
            if (choice < 1 || choice > 2) {
                std::cout << "Invalid choice! Please enter 1 or 2: ";
            }
        } catch (const std::exception& e) {
            std::cout << "Invalid input! Please enter 1 or 2: ";
            choice = 0;
        }
    }

    switch (choice)
    {
    case 1:
        gameSettings.currentMode = CLASSIC;
        std::cout << "✓ Classic mode selected" << std::endl;
        break;
    case 2:
        gameSettings.currentMode = TIME_ATTACK;
        std::cout << "✓ Time Attack mode selected" << std::endl;
        break;
    }

    initializeGameMode();
    
    std::cout << "\nPress ENTER to start the game...";
    std::string dummy;
    std::getline(std::cin, dummy);
    std::cout << "Starting game..." << std::endl;
}

void Game::initializeGameMode()
{
    // Reset common variables
    score = 0;
    gameCompleted = false;

    switch (gameSettings.currentMode)
    {
    case CLASSIC:
        totalTargets = gameSettings.targetGoal;
        gameTimer = gameSettings.gameTimeLimit;
        timeRemaining = gameTimer;
        std::cout << "→ CLASSIC MODE: Hit " << totalTargets << " targets in " << gameTimer << " seconds!" << std::endl;
        std::cout << "→ Note: 3 targets will be moving!" << std::endl;
        break;

    case TIME_ATTACK:
        totalTargets = 999; // Unlimited targets
        gameTimer = gameSettings.timeAttackDuration;
        timeRemaining = gameTimer;
        std::cout << "→ TIME ATTACK: Hit as many targets as possible in " << gameTimer << " seconds!" << std::endl;
        break;
    }
}

glm::vec3 Game::getDirectionalPosition(int direction, int index, int totalCount)
{
    // Base distance from player - shorter for TIME_ATTACK for faster gameplay
    float baseDistance = (gameSettings.currentMode == TIME_ATTACK) ? 6.0f : 10.0f;
    float spacing = (gameSettings.currentMode == TIME_ATTACK) ? 1.8f : 2.5f; // Closer spacing for TIME_ATTACK
    
    glm::vec3 position;
    
    switch (direction)
    {
    case 0: // Forward (negative Z)
        position = glm::vec3(
            -5.0f + (index % 5) * spacing,  // Spread horizontally in rows
            1.0f + (index / 5) * 1.5f,      // Stack vertically
            -(baseDistance + (index / 5) * spacing) // Forward direction
        );
        break;
        
    case 1: // Backward (positive Z)
        position = glm::vec3(
            -5.0f + (index % 5) * spacing,  // Spread horizontally in rows
            1.0f + (index / 5) * 1.5f,      // Stack vertically
            baseDistance + (index / 5) * spacing   // Backward direction
        );
        break;
        
    case 2: // Left (negative X)
        position = glm::vec3(
            -(baseDistance + (index / 5) * spacing), // Left direction
            1.0f + (index / 5) * 1.5f,      // Stack vertically
            -5.0f + (index % 5) * spacing   // Spread along Z-axis
        );
        break;
        
    case 3: // Right (positive X)
        position = glm::vec3(
            baseDistance + (index / 5) * spacing,   // Right direction
            1.0f + (index / 5) * 1.5f,      // Stack vertically
            -5.0f + (index % 5) * spacing   // Spread along Z-axis
        );
        break;
    }
    
    // Add slight random variation to avoid perfect grid
    position.x += ((rand() % 100) / 100.0f - 0.5f);
    position.y += ((rand() % 100) / 100.0f - 0.5f);
    position.z += ((rand() % 100) / 100.0f - 0.5f);
    
    return position;
}

void Game::createTargets()
{
    targets.clear();

    // Choose a random direction for target spawning
    int direction = rand() % 4; // 0=forward, 1=backward, 2=left, 3=right
    std::string directionName[] = {"FORWARD", "BACKWARD", "LEFT", "RIGHT"};
    std::cout << "Spawning targets in " << directionName[direction] << " direction" << std::endl;

    switch (gameSettings.currentMode)
    {
    case CLASSIC:
        // Create all targets in the chosen direction
        for (int i = 0; i < totalTargets; i++)
        {
            glm::vec3 position = getDirectionalPosition(direction, i, totalTargets);
            
            auto target = std::make_unique<Target>(position, glm::vec3(0.5f));
            target->isActive = true;
            
            // Make first 3 targets moving in classic mode
            if (i < 3) {
                target->isMoving = true;
                target->movementBounds = position;
                target->movementRange = 3.0f;
                
                // Random movement velocity
                target->velocity = glm::vec3(
                    (rand() % 3 - 1) * 2.0f,  // -2 to 2 on X axis
                    (rand() % 2 - 1) * 1.0f,  // -1 to 1 on Y axis  
                    (rand() % 3 - 1) * 2.0f   // -2 to 2 on Z axis
                );
                
                std::cout << "Target " << (i+1) << " is moving!" << std::endl;
            }
            
             targets.push_back(std::move(target));
        }
        break;

    case TIME_ATTACK:
        // Create initial targets in the chosen direction
        for (int i = 0; i < gameSettings.maxTargetsOnScreen; i++)
        {
            glm::vec3 position = getDirectionalPosition(direction, i, gameSettings.maxTargetsOnScreen);
            
            auto target = std::make_unique<Target>(position, glm::vec3(0.5f));
            target->isActive = true;
            targets.push_back(std::move(target));
        }
        break;
    }
}

void Game::spawnNewTarget()
{
    // Use directional spawning for new targets too
    int direction = rand() % 4; // 0=forward, 1=backward, 2=left, 3=right
    int targetCount = targets.size();
    
    glm::vec3 position = getDirectionalPosition(direction, targetCount, targetCount + 1);
    
    auto target = std::make_unique<Target>(position, glm::vec3(0.5f));
    target->isActive = true;

    targets.push_back(std::move(target));
}

void Game::updateGameMode(float deltaTime)
{
    switch (gameSettings.currentMode)
    {
    case TIME_ATTACK:
        // Spawn new targets to replace hit ones
        if (targets.size() < gameSettings.maxTargetsOnScreen)
        {
            spawnNewTarget();
        }
        break;

    case CLASSIC:
        // No special update needed
        break;
    }
}

void Game::checkGameModeCompletion()
{
    switch (gameSettings.currentMode)
    {
    case CLASSIC:
        if (score >= totalTargets)
        {
            gameCompleted = true;
            float completionTime = gameTimer - timeRemaining;
            std::cout << "SUCCESS! You hit all " << totalTargets << " targets!" << std::endl;
            std::cout << "Completion time: " << std::fixed << std::setprecision(1) << completionTime << " seconds" << std::endl;
            std::cout << "Time remaining: " << std::fixed << std::setprecision(1) << timeRemaining << " seconds" << std::endl;
            showRestartOptions();
        }
        else if (timeRemaining <= 0)
        {
            gameCompleted = true;
            std::cout << "TIME UP! Final score: " << score << "/" << totalTargets << std::endl;
            showRestartOptions();
        }
        break;

    case TIME_ATTACK:
        if (timeRemaining <= 0)
        {
            gameCompleted = true;
            std::cout << "TIME UP! You hit " << score << " targets in " << gameSettings.timeAttackDuration << " seconds!" << std::endl;
            showRestartOptions();
        }
        break;
    }
}

void Game::setupCrosshair()
{
    // Better crosshair with thicker lines and center dot
    float crosshairVertices[] = {
        // Horizontal line (thicker)
        -0.025f,
        0.002f,
        0.0f, // Top-left
        0.025f,
        0.002f,
        0.0f, // Top-right
        0.025f,
        -0.002f,
        0.0f, // Bottom-right
        -0.025f,
        -0.002f,
        0.0f, // Bottom-left

        // Vertical line (thicker)
        0.002f,
        -0.025f,
        0.0f, // Top-left
        0.002f,
        0.025f,
        0.0f, // Top-right
        -0.002f,
        0.025f,
        0.0f, // Bottom-right
        -0.002f,
        -0.025f,
        0.0f, // Bottom-left

        // Center dot
        -0.003f,
        -0.003f,
        0.0f,
        0.003f,
        -0.003f,
        0.0f,
        0.003f,
        0.003f,
        0.0f,
        -0.003f,
        0.003f,
        0.0f,
    };

    unsigned int crosshairIndices[] = {
        // Horizontal bar
        0, 1, 2, 2, 3, 0,
        // Vertical bar
        4, 5, 6, 6, 7, 4,
        // Center dot
        8, 9, 10, 10, 11, 8};

    glGenVertexArrays(1, &crosshairVAO);
    glGenBuffers(1, &crosshairVBO);

    unsigned int crosshairEBO;
    glGenBuffers(1, &crosshairEBO);

    glBindVertexArray(crosshairVAO);

    glBindBuffer(GL_ARRAY_BUFFER, crosshairVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(crosshairVertices), crosshairVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, crosshairEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(crosshairIndices), crosshairIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// Add the setupWalls method:
void Game::setupWalls()
{
    // Create wall geometry (a simple cube that we'll use for each wall)
    float wallVertices[] = {
        // Front face
        -0.5f,
        -0.5f,
        0.5f,
        0.0f,
        0.0f,
        0.5f,
        -0.5f,
        0.5f,
        1.0f,
        0.0f,
        0.5f,
        0.5f,
        0.5f,
        1.0f,
        1.0f,
        -0.5f,
        0.5f,
        0.5f,
        0.0f,
        1.0f,

        // Back face
        -0.5f,
        -0.5f,
        -0.5f,
        1.0f,
        0.0f,
        0.5f,
        -0.5f,
        -0.5f,
        0.0f,
        0.0f,
        0.5f,
        0.5f,
        -0.5f,
        0.0f,
        1.0f,
        -0.5f,
        0.5f,
        -0.5f,
        1.0f,
        1.0f,
    };

    unsigned int wallIndices[] = {
        // Front face
        0, 1, 2, 2, 3, 0,
        // Back face
        4, 5, 6, 6, 7, 4,
        // Left face
        7, 3, 0, 0, 4, 7,
        // Right face
        1, 5, 6, 6, 2, 1,
        // Top face
        3, 2, 6, 6, 7, 3,
        // Bottom face
        0, 1, 5, 5, 4, 0};

    glGenVertexArrays(1, &wallVAO);
    glGenBuffers(1, &wallVBO);
    glGenBuffers(1, &wallEBO);

    glBindVertexArray(wallVAO);

    glBindBuffer(GL_ARRAY_BUFFER, wallVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(wallVertices), wallVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, wallEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(wallIndices), wallIndices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// Add the renderWalls method:
void Game::renderWalls()
{
    wallShader->use();

    // Set wall color (gray stone color)
    wallShader->setVec3("wallColor", glm::vec3(0.6f, 0.6f, 0.6f));

    glBindVertexArray(wallVAO);

    // North wall
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, WALL_HEIGHT / 2 - 2.0f, -WORLD_SIZE));
    model = glm::scale(model, glm::vec3(WORLD_SIZE * 2, WALL_HEIGHT, 1.0f));
    wallShader->setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    // South wall
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, WALL_HEIGHT / 2 - 2.0f, WORLD_SIZE));
    model = glm::scale(model, glm::vec3(WORLD_SIZE * 2, WALL_HEIGHT, 1.0f));
    wallShader->setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    // East wall
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(WORLD_SIZE, WALL_HEIGHT / 2 - 2.0f, 0.0f));
    model = glm::scale(model, glm::vec3(1.0f, WALL_HEIGHT, WORLD_SIZE * 2));
    wallShader->setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    // West wall
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-WORLD_SIZE, WALL_HEIGHT / 2 - 2.0f, 0.0f));
    model = glm::scale(model, glm::vec3(1.0f, WALL_HEIGHT, WORLD_SIZE * 2));
    wallShader->setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
}

// Add wall collision detection:
bool Game::checkWallCollision(const glm::vec3 &position, float playerRadius)
{
    // Check boundaries - if position is OUTSIDE the walls, return true (collision)
    if (position.x - playerRadius <= -WORLD_SIZE || position.x + playerRadius >= WORLD_SIZE ||
        position.z - playerRadius <= -WORLD_SIZE || position.z + playerRadius >= WORLD_SIZE)
    {
        return true; // Collision detected - player is hitting wall
    }
    return false; // No collision - player is within bounds
}

void Game::setupGround()
{
    // Create a large ground plane
    float groundVertices[] = {
        // positions          // texture coords
        -50.0f, -2.0f, -50.0f, 0.0f, 0.0f,
        50.0f, -2.0f, -50.0f, 10.0f, 0.0f,
        50.0f, -2.0f, 50.0f, 10.0f, 10.0f,
        -50.0f, -2.0f, 50.0f, 0.0f, 10.0f};

    unsigned int groundIndices[] = {
        0, 1, 2, // first triangle
        2, 3, 0  // second triangle
    };

    glGenVertexArrays(1, &groundVAO);
    glGenBuffers(1, &groundVBO);
    glGenBuffers(1, &groundEBO);

    glBindVertexArray(groundVAO);

    glBindBuffer(GL_ARRAY_BUFFER, groundVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(groundVertices), groundVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, groundEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(groundIndices), groundIndices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Game::gameLoop()
{
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput();
        update(deltaTime);
        render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

void Game::processInput()
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Handle restart functionality
    static bool rKeyWasPressed = false;
    bool rKeyCurrentlyPressed = (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS);
    
    if (rKeyCurrentlyPressed && !rKeyWasPressed)
    {
        if (gameCompleted || waitingForRestart)
        {
            restartGame();
        }
        else
        {
            std::cout << "Press R again to restart the current game..." << std::endl;
            static bool confirmRestart = false;
            if (confirmRestart)
            {
                restartGame();
                confirmRestart = false;
            }
            else
            {
                confirmRestart = true;
            }
        }
    }
    rKeyWasPressed = rKeyCurrentlyPressed;

    // Handle new game mode selection
    static bool nKeyWasPressed = false;
    bool nKeyCurrentlyPressed = (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS);
    
    if (nKeyCurrentlyPressed && !nKeyWasPressed && (gameCompleted || waitingForRestart))
    {
        // Toggle between game modes
        if (gameSettings.currentMode == CLASSIC)
        {
            gameSettings.currentMode = TIME_ATTACK;
            std::cout << "Mode changed to: TIME ATTACK" << std::endl;
        }
        else
        {
            gameSettings.currentMode = CLASSIC;
            std::cout << "Mode changed to: CLASSIC" << std::endl;
        }
        
        std::cout << "Press R to start with new mode, or N to change mode again" << std::endl;
    }
    nKeyWasPressed = nKeyCurrentlyPressed;

    // Don't process game controls if game is completed and waiting for restart
    if (gameCompleted && waitingForRestart)
        return;

    static bool tabKeyWasPressed = false;
    static bool mouseCaptured = true;
    bool tabKeyCurrentlyPressed = (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS);

    if (tabKeyCurrentlyPressed && !tabKeyWasPressed)
    {
        mouseCaptured = !mouseCaptured;
        if (mouseCaptured)
        {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            std::cout << "Mouse captured - Press TAB to release" << std::endl;
        }
        else
        {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            std::cout << "Mouse released - Press TAB to capture" << std::endl;
        }
    }
    tabKeyWasPressed = tabKeyCurrentlyPressed;

    // Store camera position before movement
    glm::vec3 oldPosition = camera.Position;

    // Movement controls
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);

    // Jump control (Space key)
    static bool isJumping = false;
    static float jumpVelocity = 0.0f;
    const float jumpHeight = 5.0f;
    const float gravity = 9.8f;
    const float groundLevel = 0.0f;

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !isJumping && camera.Position.y <= groundLevel)
    {
        isJumping = true;
        jumpVelocity = jumpHeight;
    }

    // Apply jump physics
    if (isJumping)
    {
        camera.Position.y += jumpVelocity * deltaTime;
        jumpVelocity -= gravity * deltaTime;

        // Check if landed
        if (camera.Position.y <= groundLevel)
        {
            camera.Position.y = groundLevel;
            isJumping = false;
            jumpVelocity = 0.0f;
        }
    }

    // Ground collision - prevent camera from going below ground level
    // Player height above ground (ground is at Y = -2.0)
    if (camera.Position.y < groundLevel)
    {
        camera.Position.y = groundLevel;
    }
}

void Game::update(float deltaTime)
{
    if (!gameCompleted && timeRemaining > 0)
    {
        timeRemaining -= deltaTime;

        // Update mode-specific logic
        updateGameMode(deltaTime);
        
        // Update moving targets
        for (auto& target : targets) {
            if (target->isActive) {
                target->updateMovement(deltaTime);
            }
        }
    }

    // Only check game completion if game is not already completed and not waiting for restart
    if (!gameCompleted && !waitingForRestart)
    {
        checkGameModeCompletion();
    }
}

void Game::render()
{
    // Set background color based on game state
    if (gameCompleted)
    {
        if (score == totalTargets)
        {
            glClearColor(0.1f, 0.6f, 0.1f, 1.0f); // Bright green for success
        }
        else
        {
            glClearColor(0.6f, 0.1f, 0.1f, 1.0f); // Red for time up/failure
        }
    }
    else
    {
        glClearColor(0.5f, 0.7f, 1.0f, 1.0f); // Sky blue background
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set up common matrices for 3D rendering (DECLARE ONLY ONCE)
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    glm::mat4 view = camera.GetViewMatrix();

    // Render ground first
    groundShader->use();
    groundShader->setMat4("projection", projection);
    groundShader->setMat4("view", view);
    renderGround();

    // Render walls
    wallShader->use();
    wallShader->setMat4("projection", projection);
    wallShader->setMat4("view", view);
    renderWalls();

    // Render 3D targets
    targetShader->use();
    targetShader->setMat4("projection", projection);
    targetShader->setMat4("view", view);

    for (const auto &target : targets)
    {
        if (target->isActive)
        {
            target->draw(*targetShader, view, projection);
        }
    }

    // Render 2D crosshair overlay
    renderCrosshair();

    // Update window title with current game state
    updateWindowTitle();
}
void Game::renderGround()
{
    groundShader->use();

    glm::mat4 model = glm::mat4(1.0f);
    groundShader->setMat4("model", model);

    // Set ground color (brown/dirt color)
    groundShader->setVec3("groundColor", glm::vec3(0.4f, 0.3f, 0.2f));

    glBindVertexArray(groundVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}
void Game::renderCrosshair()
{
    glDisable(GL_DEPTH_TEST);
    crosshairShader->use();

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);

    crosshairShader->setMat4("model", model);
    crosshairShader->setMat4("view", view);
    crosshairShader->setMat4("projection", projection);

    // Dynamic crosshair color with pulse
    if (gameCompleted)
    {
        crosshairShader->setVec3("crosshairColor", glm::vec3(0.0f, 1.0f, 0.0f));
    }
    else
    {
        float pulse = sin(glfwGetTime() * 2.0f) * 0.1f + 0.9f;
        glm::vec3 color = glm::vec3(1.0f, 1.0f, 1.0f) * pulse;
        crosshairShader->setVec3("crosshairColor", color);
    }

    glBindVertexArray(crosshairVAO);
    glDrawElements(GL_TRIANGLES, 18, GL_UNSIGNED_INT, 0); // 6 triangles
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
}

// --- Callback Implementations (Static wrappers) ---
void Game::framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void Game::mouse_callback(GLFWwindow *window, double xposIn, double yposIn)
{
    // Retrieve the Game instance from the window's user pointer
    Game *game = static_cast<Game *>(glfwGetWindowUserPointer(window));
    if (!game)
        return;

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (game->firstMouse)
    {
        game->lastX = xpos;
        game->lastY = ypos;
        game->firstMouse = false;
    }

    float xoffset = xpos - game->lastX;
    float yoffset = game->lastY - ypos; // reversed since y-coordinates go from bottom to top

    game->lastX = xpos;
    game->lastY = ypos;

    game->camera.ProcessMouseMovement(xoffset, yoffset);
}

void Game::mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    Game *game = static_cast<Game *>(glfwGetWindowUserPointer(window));
    if (!game)
        return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        if (game->gameCompleted)
        {
            return;
        }

        bool hitAnyTarget = false;
        for (auto &target : game->targets)
        {
            if (target->isActive && target->checkHit(game->camera))
            {
                target->isActive = false;
                game->score++;
                hitAnyTarget = true;
                std::cout << "Target hit! Score: " << game->score;

                // Show different info based on mode
                switch (game->gameSettings.currentMode)
                {
                case CLASSIC:
                    std::cout << " / " << game->totalTargets;
                    break;
                case TIME_ATTACK:
                    std::cout << " | Time: " << (int)game->timeRemaining << "s";
                    break;
                }
                std::cout << std::endl;

                // Spawn new target for time attack mode
                if (game->gameSettings.currentMode == TIME_ATTACK)
                {
                    game->spawnNewTarget();
                }
                break;
            }
        }

        // Only check game completion if not already completed
        if (!game->gameCompleted && !game->waitingForRestart)
        {
            game->checkGameModeCompletion();
        }
    }
}

void Game::showRestartOptions()
{
    // Only show restart options once
    if (waitingForRestart)
        return;
        
    waitingForRestart = true;
    
    // Release mouse cursor so user can see it and interact
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    
    std::cout << "\n=== GAME COMPLETED ===" << std::endl;
    std::cout << "Current mode: " << (gameSettings.currentMode == CLASSIC ? "CLASSIC" : "TIME_ATTACK") << std::endl;
    std::cout << "\nPress these keys in the GAME WINDOW:" << std::endl;
    std::cout << "R - Restart with current mode (" << (gameSettings.currentMode == CLASSIC ? "CLASSIC" : "TIME_ATTACK") << ")" << std::endl;
    std::cout << "N - Change mode (toggles between CLASSIC/TIME_ATTACK)" << std::endl;
    std::cout << "ESC - Exit game" << std::endl;
    std::cout << "\nMouse cursor is now visible - click on game window and press a key" << std::endl;
}

void Game::restartGame()
{
    std::cout << "\n=== RESTARTING GAME ===" << std::endl;
    resetGameState();
    initializeGameMode();
    createTargets();
    
    // Recapture mouse for gameplay
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    
    // Update window title with new mode
    updateWindowTitle();
    
    std::cout << "Game restarted! Current mode: " << 
        (gameSettings.currentMode == CLASSIC ? "CLASSIC" : "TIME_ATTACK") << std::endl;
    std::cout << "Controls: WASD to move, Mouse to look, Left Click to shoot" << std::endl;
    std::cout << "Press TAB to toggle mouse cursor" << std::endl;
    std::cout << "Press R to restart or N for new mode selection" << std::endl;
    std::cout << "Score: " << score << " / " << totalTargets << std::endl;
    std::cout << "Good luck!" << std::endl;
}

void Game::resetGameState()
{
    gameCompleted = false;
    waitingForRestart = false;
    score = 0;
    
    // Reset camera position
    camera.Position = glm::vec3(0.0f, 0.0f, 3.0f);
    camera.Front = glm::vec3(0.0f, 0.0f, -1.0f);
    camera.Yaw = YAW;
    camera.Pitch = PITCH;
    
    // Clear existing targets
    targets.clear();
}

void Game::updateWindowTitle()
{
    std::string modeStr = (gameSettings.currentMode == CLASSIC) ? "CLASSIC" : "TIME_ATTACK";
    std::string baseTitle = "FPS Target Game [" + modeStr + "]";
    
    if (gameCompleted)
    {
        if (gameSettings.currentMode == CLASSIC && score >= totalTargets)
        {
            float completionTime = gameTimer - timeRemaining;
            std::ostringstream timeStream;
            timeStream << std::fixed << std::setprecision(1) << completionTime;
            
            std::string title = baseTitle + " - SUCCESS! Score: " +
                                std::to_string(score) + "/" + std::to_string(totalTargets) +
                                " | Completed in: " + timeStream.str() + "s";
            glfwSetWindowTitle(window, title.c_str());
        }
        else if (gameSettings.currentMode == TIME_ATTACK)
        {
            std::string title = baseTitle + " - TIME UP! Final Score: " + std::to_string(score) +
                                " targets in " + std::to_string((int)gameSettings.timeAttackDuration) + "s";
            glfwSetWindowTitle(window, title.c_str());
        }
        else
        {
            std::string title = baseTitle + " - TIME UP! Score: " +
                                std::to_string(score) + "/" + std::to_string(totalTargets);
            glfwSetWindowTitle(window, title.c_str());
        }
    }
    else
    {
        if (gameSettings.currentMode == CLASSIC)
        {
            std::string title = baseTitle + " - Score: " +
                                std::to_string(score) + "/" + std::to_string(totalTargets) +
                                " | Time: " + std::to_string((int)timeRemaining) + "s";
            glfwSetWindowTitle(window, title.c_str());
        }
        else // TIME_ATTACK
        {
            std::string title = baseTitle + " - Score: " + std::to_string(score) +
                                " | Time: " + std::to_string((int)timeRemaining) + "s";
            glfwSetWindowTitle(window, title.c_str());
        }
    }
}
