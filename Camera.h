#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

class Camera {
public:
    // Third-person chase camera. Distance stays tied to the final car scale.
    float followDistance = 4.6f;
    float followHeight = 1.9f;
    float lerpSpeed = 5.0f;

    glm::vec3 position = glm::vec3(0.0f, 3.5f, 8.0f);
    glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

    void update(const glm::vec3& carPos, float carYaw, float deltaTime) {
        float yawRad = glm::radians(carYaw);
        glm::vec3 carForward = glm::vec3(sinf(yawRad), 0.0f, cosf(yawRad));
        glm::vec3 targetPos = carPos - carForward * followDistance + glm::vec3(0.0f, followHeight, 0.0f);

        float t = glm::clamp(lerpSpeed * deltaTime, 0.0f, 1.0f);
        position = glm::mix(position, targetPos, t);

        glm::vec3 lookAtPos = carPos + glm::vec3(0.0f, 0.35f, 0.0f);
        front = glm::normalize(lookAtPos - position);
    }

    glm::mat4 getViewMatrix() const {
        return glm::lookAt(position, position + front, up);
    }

    glm::mat4 getProjectionMatrix(float aspect,
                                  float fov = 40.0f,
                                  float zNear = 0.1f,
                                  float zFar = 1000.0f) const {
        return glm::perspective(glm::radians(fov), aspect, zNear, zFar);
    }
};
