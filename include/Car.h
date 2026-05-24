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

    // --- 기본 물리 변수 ---
    float speed = 0.0f;
    float maxSpeed = 25.0f;         // 기본 최고 속도
    float acceleration = 12.0f;
    float brakeForce = 18.0f;
    float friction = 6.0f;
    float turnSpeed = 75.0f;
    float wheelRoll = 0.0f;

    // --- 드리프트용 변수 ---
    bool isDrifting = false;
    float driftTurnMultiplier = 1.8f; 
    float driftFriction = 4.0f;       
    float visualYawOffset = 0.0f;     

    glm::vec3 modelScale = glm::vec3(0.0028f);

    void processInput(GLFWwindow* window, float deltaTime) {
        bool forward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
        bool backward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
        bool left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
        bool right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
        bool boost = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
        bool driftKey = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;

        // 부스트 여부에 따른 가속도와 가상의 목표 최고 속도 세팅
        float currentAccel = boost ? (acceleration * 2.5f) : acceleration;
        float targetMaxSpeed = boost ? (maxSpeed * 2.2f) : maxSpeed; 

        // 1. 가속 및 기본 마찰 처리
        if (forward) {
            // 최고 속도 이하일 때만 가속을 더함 (★절대 곱하기(*=) 연산 금지!)
            if (speed < targetMaxSpeed) {
                speed += currentAccel * deltaTime;
            }
        } else if (backward) {
            speed -= brakeForce * deltaTime;
        } else {
            // 자연 감속
            if (speed > 0.0f) speed = std::max(0.0f, speed - friction * deltaTime);
            else if (speed < 0.0f) speed = std::min(0.0f, speed + friction * deltaTime);
        }

        // 2. 드리프트 판정 및 드리프트 감속
        if (driftKey && speed > maxSpeed * 0.4f && (left || right)) {
            isDrifting = true;
            float currentDriftDecel = driftFriction * 15.0f;
            speed = std::max(0.0f, speed - currentDriftDecel * deltaTime);
        } else {
            isDrifting = false;
        }

        // 3. 부스트 해제 시 부드러운 감속 처리 (Soft Limiter)
        // 강제로 속도를 반토막 내지 않고, 목표 속도를 초과했을 때 공기 저항으로 제어합니다.
        if (speed > targetMaxSpeed) {
            float airDrag = friction * 4.0f; // 일반 마찰보다 4배 강한 저항
            speed -= airDrag * deltaTime;
            if (speed < targetMaxSpeed) {
                speed = targetMaxSpeed;
            }
        }

        // 후진 속도 상한선
        if (speed < -maxSpeed * 0.5f) {
            speed = -maxSpeed * 0.5f;
        }
        
        // ★ 우주 돌파 방지용 절대 물리 상한선 (Hard Limiter 안전장치)
        float absoluteMaxSpeed = maxSpeed * 2.5f;
        if (speed > absoluteMaxSpeed) {
            speed = absoluteMaxSpeed;
        }

        // 4. 회전 (Turn) 계산 조율
        // 속도 비율 계산 시 분모를 고정하여 부스트 해제 직후 핸들이 급격하게 도는 현상 방지
        float speedRatio = glm::clamp(glm::abs(speed) / absoluteMaxSpeed, 0.0f, 1.0f);
        float currentTurnSpeed = isDrifting ? (turnSpeed * driftTurnMultiplier) : turnSpeed;
        float effectiveTurn = currentTurnSpeed * speedRatio * deltaTime;
        if (speed < 0.0f) effectiveTurn = -effectiveTurn;

        if (left) yaw += effectiveTurn;
        if (right) yaw -= effectiveTurn;

        // 5. 시각적 드리프트 각도 미세 조정 (원하는 대로 8도선으로 축소 완료)
        float targetVisualYaw = 0.0f;
        if (isDrifting) {
            if (left) targetVisualYaw = 8.0f;       
            else if (right) targetVisualYaw = -8.0f; 
        }
        visualYawOffset = glm::mix(visualYawOffset, targetVisualYaw, 8.0f * deltaTime);

        // 6. 최종 위치 이동 반영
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
        
        float finalVisualYaw = yaw + visualYawOffset;
        model = glm::rotate(model, glm::radians(finalVisualYaw), glm::vec3(0.0f, 1.0f, 0.0f));
        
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