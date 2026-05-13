#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>

#include "Model.h"
#include "Shader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

class Car {
public:
    glm::vec3 position = glm::vec3(0.0f, 0.1f, 0.0f);
    float yaw = 0.0f;

    // Simple arcade physics values. Y motion is handled by terrain collision in main.
    float speed = 0.0f;
    float maxSpeed = 20.0f;
    float acceleration = 12.0f;
    float brakeForce = 18.0f;
    float friction = 6.0f;
    float turnSpeed = 80.0f;
    float wheelRoll = 0.0f;

    // The car is intentionally tiny because the island model is scaled to road width.
    glm::vec3 modelScale = glm::vec3(0.0028f);

    void processInput(GLFWwindow* window, float deltaTime) {
        bool forward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
        bool backward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
        bool left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
        bool right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;

        if (forward) {
            speed += acceleration * deltaTime;
        } else if (backward) {
            speed -= brakeForce * deltaTime;
        } else {
            if (speed > 0.0f) {
                speed = std::max(0.0f, speed - friction * deltaTime);
            } else if (speed < 0.0f) {
                speed = std::min(0.0f, speed + friction * deltaTime);
            }
        }
        speed = glm::clamp(speed, -maxSpeed * 0.5f, maxSpeed);

        float speedRatio = glm::abs(speed) / maxSpeed;
        float effectiveTurn = turnSpeed * speedRatio * deltaTime;
        if (speed < 0.0f) {
            effectiveTurn = -effectiveTurn;
        }

        if (left) {
            yaw += effectiveTurn;
        }
        if (right) {
            yaw -= effectiveTurn;
        }

        position += getForward() * speed * deltaTime;

        constexpr float wheelRadius = 0.065f;
        wheelRoll -= (speed * deltaTime) / wheelRadius;
    }

    glm::vec3 getForward() const {
        float yawRad = glm::radians(yaw);
        return glm::normalize(glm::vec3(sinf(yawRad), 0.0f, cosf(yawRad)));
    }

    glm::mat4 getModelMatrix() const {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, position);
        model = glm::rotate(model, glm::radians(yaw), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, modelScale);
        return model;
    }

    void draw(const Shader& shader, const Model& carModel) const {
        shader.setMat4("model", getModelMatrix());
        carModel.draw(shader);
    }

    float getSpeedKmh() const { return glm::abs(speed) * 3.6f; }
    float getYaw() const { return yaw; }
    glm::vec3 getPosition() const { return position; }
};

class WheelRenderer {
public:
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int EBO = 0;
    unsigned int indexCount = 0;
    unsigned int blackTexture = 0;

    void build(int segments = 24) {
        std::vector<float> verts;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= segments; ++i) {
            float a = (float)i / (float)segments * 6.2831853f;
            float y = std::cos(a);
            float z = std::sin(a);
            verts.insert(verts.end(), { -0.5f, y, z, 0.0f, y, z, (float)i / segments, 0.0f });
            verts.insert(verts.end(), {  0.5f, y, z, 0.0f, y, z, (float)i / segments, 1.0f });
        }

        for (int i = 0; i < segments; ++i) {
            unsigned int a = i * 2;
            unsigned int b = a + 1;
            unsigned int c = a + 2;
            unsigned int d = a + 3;
            indices.insert(indices.end(), { a, c, b, b, c, d });
        }
        indexCount = static_cast<unsigned int>(indices.size());

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);

        unsigned char black[] = { 16, 15, 13, 255 };
        glGenTextures(1, &blackTexture);
        glBindTexture(GL_TEXTURE_2D, blackTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, black);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }

    void draw(const Shader& shader, const glm::mat4& carBase, float wheelRoll) const {
        if (!VAO) {
            return;
        }

        shader.setInt("material.texture_diffuse1", 0);
        shader.setInt("material.texture_specular1", 1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, blackTexture);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, blackTexture);

        const std::array<glm::vec3, 4> wheelPositions = {
            glm::vec3(-0.22f, 0.064f, -0.36f),
            glm::vec3( 0.22f, 0.064f, -0.36f),
            glm::vec3(-0.22f, 0.064f,  0.33f),
            glm::vec3( 0.22f, 0.064f,  0.33f)
        };

        glBindVertexArray(VAO);
        for (const glm::vec3& pos : wheelPositions) {
            glm::mat4 wheel = carBase;
            wheel = glm::translate(wheel, pos);
            wheel = glm::rotate(wheel, wheelRoll, glm::vec3(1.0f, 0.0f, 0.0f));
            wheel = glm::scale(wheel, glm::vec3(0.049f, 0.064f, 0.064f));
            shader.setMat4("model", wheel);
            glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        }
        glBindVertexArray(0);
    }
};
