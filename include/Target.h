// include/Target.h
#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cfloat> // For FLT_MAX

// Forward declarations to avoid circular includes
class Shader;
class Camera;

class Target {
public:
    glm::vec3 position;
    glm::vec3 scale;
    bool isActive;
    
    // Movement properties
    bool isMoving;
    glm::vec3 velocity;
    glm::vec3 movementBounds;
    float movementRange;

    Target(glm::vec3 pos, glm::vec3 s = glm::vec3(0.5f));
    ~Target();

    void draw(const Shader& shader, const glm::mat4& view, const glm::mat4& projection);
    bool checkHit(const Camera& camera); // Ray-casting hit check
    void updateMovement(float deltaTime); // Update target movement

private:
    unsigned int VAO, VBO, EBO;
    void setupMesh();
};