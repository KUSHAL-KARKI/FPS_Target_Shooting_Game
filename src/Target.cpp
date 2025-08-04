// src/Target.cpp
#include "Target.h"
#include "Game.h" // For Shader and Camera class definitions
#include <iostream>
#include <algorithm> // For std::swap in checkHit

// Cube vertices (positions and normals). Normals are not used by the simple shader,
// but good practice for future lighting.
float vertices[] = {
    // positions          // normals
    // Back face
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
     0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

    // Front face
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
     0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,

    // Left face
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
    -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

    // Right face
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
     0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
     0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

    // Bottom face
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
     0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

    // Top face
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
};

Target::Target(glm::vec3 pos, glm::vec3 s) : position(pos), scale(s), isActive(true),
    isMoving(false), velocity(0.0f), movementRange(3.0f) {
    setupMesh();
    movementBounds = position; // Initialize movement bounds around spawn position
}

Target::~Target() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    // No EBO as using duplicate vertices for each face
}

void Target::setupMesh() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Normal attribute (not strictly needed for basic unlit, but keeping for structure)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0); // Unbind VAO
}

void Target::draw(const Shader& shader, const glm::mat4& view, const glm::mat4& projection) {
    if (!isActive) return;

    shader.use(); // This now correctly calls a const method

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, position);
    model = glm::scale(model, scale); // Scale the target cube

    shader.setMat4("model", model);
    shader.setVec3("objectColor", glm::vec3(0.8f, 0.1f, 0.1f)); // Red color for targets

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36); // A cube has 36 vertices
    glBindVertexArray(0);
}

bool Target::checkHit(const Camera& camera) {
    // Basic Ray-AABB intersection test
    // Camera.Position is ray origin
    // Camera.Front is ray direction (unit vector)

    glm::vec3 rayOrigin = camera.Position;
    glm::vec3 rayDir = camera.Front;

    // AABB min/max points in world space
    // Assuming target's local coordinates are -0.5 to 0.5, scaled by 'scale'
    glm::vec3 minBound = position - scale * 0.5f;
    glm::vec3 maxBound = position + scale * 0.5f;

    // Ray-Box intersection algorithm (slab method)
    float tMin = 0.0f; // Minimum intersection distance (must be > 0 for hits in front)
    float tMax = FLT_MAX; // Max intersection distance

    for (int i = 0; i < 3; ++i) { // Check for x, y, and z axes
        if (glm::abs(rayDir[i]) < 1e-6) { // Ray is parallel to this axis's plane
            if (rayOrigin[i] < minBound[i] || rayOrigin[i] > maxBound[i]) {
                return false; // No hit, ray originates outside the box
            }
        } else {
            float t1 = (minBound[i] - rayOrigin[i]) / rayDir[i];
            float t2 = (maxBound[i] - rayOrigin[i]) / rayDir[i];

            if (t1 > t2) std::swap(t1, t2); // Ensure t1 is smaller than t2

            tMin = glm::max(tMin, t1);
            tMax = glm::min(tMax, t2);

            if (tMin > tMax) return false; // No intersection along this axis, so no overall intersection
        }
    }

    // If tMax is negative, the intersection is behind the ray origin
    // If tMin is greater than a reasonable distance, don't consider it a hit.
    // We only care about intersections that are in front of the camera (tMin > 0.0f)
    // and within a reasonable range (e.g., 100 units).
    return tMin > 0.0f && tMin < 100.0f; // Limit hit distance to 100 units
}

void Target::updateMovement(float deltaTime) {
    if (!isMoving || !isActive) return;
    
    // Update position based on velocity
    position += velocity * deltaTime;
    
    // Bounce off movement boundaries (X and Z axes)
    if (position.x > movementBounds.x + movementRange || position.x < movementBounds.x - movementRange) {
        velocity.x = -velocity.x;
    }
    if (position.z > movementBounds.z + movementRange || position.z < movementBounds.z - movementRange) {
        velocity.z = -velocity.z;
    }
    
    // Keep targets within reasonable Y bounds
    if (position.y < movementBounds.y - 0.5f || position.y > movementBounds.y + 1.5f) {
        velocity.y = -velocity.y;
    }
}