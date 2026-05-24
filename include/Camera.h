#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

class Camera {
public:
    float followDistance = 8.0f;
    float followHeight = 2.5f;
    
    // 마우스 회전용 변수
    float Yaw = -90.0f; // 초기 방향
    float Pitch = 0.0f;

    glm::vec3 position = glm::vec3(0.0f, 3.5f, 8.0f);
    glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

    void update(const glm::vec3& carPos, float carYaw, float deltaTime) {
        // 카메라를 Yaw/Pitch를 이용해 자동차 중심으로 회전시킴
        float yawRad = glm::radians(Yaw);
        float pitchRad = glm::radians(Pitch);

        // 구면 좌표계(Spherical Coordinates)로 카메라 위치 계산
        float offsetX = followDistance * cos(pitchRad) * sin(yawRad);
        float offsetY = followHeight + (followDistance * sin(pitchRad));
        float offsetZ = followDistance * cos(pitchRad) * cos(yawRad);

        position = carPos + glm::vec3(offsetX, offsetY, offsetZ);
        
        // 바라보는 곳은 자동차 위치
        front = glm::normalize(carPos + glm::vec3(0.0f, 0.5f, 0.0f) - position);
    }

    void ProcessMouseMovement(float xoffset, float yoffset) {
        float sensitivity = 0.05f;
        Yaw += xoffset * sensitivity;
        Pitch += yoffset * sensitivity;

        if (Pitch > 89.0f) Pitch = 89.0f;
        if (Pitch < -89.0f) Pitch = -89.0f;
    }

    glm::mat4 getViewMatrix() const {
        return glm::lookAt(position, position + front, up);
    }


    glm::mat4 getProjectionMatrix(float aspect,
                                  float fov = 40.0f,
                                  float zNear = 0.1f,
                                  float zFar = 10000.0f) const {
        return glm::perspective(glm::radians(fov), aspect, zNear, zFar);
    }

};

