#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "Shader.h"
#include "Camera.h"
#include "Model.h"
#include "Car.h"
#include "Skybox.h"
#include "Terrain.h"

constexpr int SCR_WIDTH = 1280;
constexpr int SCR_HEIGHT = 720;
constexpr float ASPECT = (float)SCR_WIDTH / (float)SCR_HEIGHT;

void framebuffer_size_callback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}

void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }
}

int main(int argc, char** argv) {
    // Make relative asset paths work even when the exe is launched from another folder.
    if (argc > 0) {
        std::filesystem::path exePath(argv[0]);
        if (exePath.has_parent_path()) {
            std::filesystem::current_path(exePath.parent_path());
        }
    }

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Island Racing", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    Shader modelShader("shaders/model.vert", "shaders/model.frag");
    Shader skyboxShader("shaders/skybox.vert", "shaders/skybox.frag");

    Model carModel("resources/models/car/car.obj");
    Model islandModel("resources/models/island/island.obj");

    // The map scale is intentionally large so the texture roads match the car size.
    constexpr float islandScale = 0.0240f;
    Terrain terrain;
    terrain.buildCollisionFromObj("resources/models/island/island.obj", islandScale);

    std::vector<std::string> skyFaces = {
        "resources/textures/skybox/right.jpg",
        "resources/textures/skybox/left.jpg",
        "resources/textures/skybox/top.jpg",
        "resources/textures/skybox/bottom.jpg",
        "resources/textures/skybox/front.jpg",
        "resources/textures/skybox/back.jpg"
    };
    Skybox skybox(skyFaces);

    Car car;
    Camera camera;
    WheelRenderer wheelRenderer;
    wheelRenderer.build();
    car.position = glm::vec3(0.0f, 5.0f, 0.0f);

    // Warm low sun direction to match the skybox and give chrome/body highlights.
    glm::vec3 lightDir(-0.58f, -0.78f, -0.22f);
    glm::vec3 lightColor(1.0f, 0.94f, 0.82f);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
    float elapsedTime = 0.0f;
    glm::vec3 groundNormal(0.0f, 1.0f, 0.0f);

    while (!glfwWindowShouldClose(window)) {
        float cur = (float)glfwGetTime();
        deltaTime = cur - lastFrame;
        lastFrame = cur;
        elapsedTime += deltaTime;
        if (deltaTime > 0.05f) {
            deltaTime = 0.05f;
        }

        car.processInput(window, deltaTime);

        // Exact triangle sampling prevents the car from falling through steep terrain.
        glm::vec3 sampledNormal;
        float terrainHeight = terrain.getHeight(car.position.x, car.position.z, sampledNormal);
        float targetY = terrainHeight + 0.025f;
        float rideBlend = glm::clamp(10.0f * deltaTime, 0.0f, 1.0f);
        car.position.y = glm::mix(car.position.y, targetY, rideBlend);
        if (car.position.y < targetY) {
            car.position.y = targetY;
        }

        groundNormal = glm::normalize(glm::mix(groundNormal, sampledNormal, glm::clamp(6.0f * deltaTime, 0.0f, 1.0f)));

        // Build a slope-aligned basis so the car follows the island surface.
        glm::vec3 fwd = car.getForward();
        glm::vec3 right = glm::normalize(glm::cross(fwd, groundNormal));
        if (glm::length(right) < 0.001f) {
            right = glm::vec3(1.0f, 0.0f, 0.0f);
        }
        glm::vec3 adjustedFwd = glm::normalize(glm::cross(groundNormal, right));
        glm::mat4 slopeRot(
            glm::vec4(right, 0.0f),
            glm::vec4(groundNormal, 0.0f),
            glm::vec4(-adjustedFwd, 0.0f),
            glm::vec4(0.0f, 0.0f, 0.0f, 1.0f)
        );

        camera.update(car.getPosition(), car.getYaw(), deltaTime);

        glClearColor(0.1f, 0.15f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 projection = camera.getProjectionMatrix(ASPECT);

        skybox.draw(skyboxShader, view, projection);

        modelShader.use();
        modelShader.setMat4("view", view);
        modelShader.setMat4("projection", projection);
        modelShader.setVec3("lightDir", glm::normalize(lightDir));
        modelShader.setVec3("lightColor", lightColor);
        modelShader.setVec3("viewPos", camera.position);

        // Island pass: hide blue/black ocean texels from the island mesh.
        modelShader.setBool("discardBlue", true);
        modelShader.setFloat("discardSeaBelowY", 0.03f);
        modelShader.setFloat("shininess", 28.0f);
        modelShader.setFloat("ambientStrength", 0.42f);
        modelShader.setFloat("diffuseStrength", 0.85f);
        modelShader.setFloat("specularStrength", 0.08f);

        glm::mat4 islandMat = glm::scale(glm::mat4(1.0f), glm::vec3(islandScale));
        modelShader.setMat4("model", islandMat);
        islandModel.draw(modelShader);

        // Car pass: model texture is reversed, so rotate the visual model by 180 degrees.
        modelShader.setBool("discardBlue", false);
        modelShader.setFloat("discardSeaBelowY", -1000.0f);
        modelShader.setFloat("shininess", 96.0f);
        modelShader.setFloat("ambientStrength", 0.34f);
        modelShader.setFloat("diffuseStrength", 0.85f);
        modelShader.setFloat("specularStrength", 0.55f);

        glm::mat4 carBase = glm::mat4(1.0f);
        carBase = glm::translate(carBase, car.getPosition());
        carBase = carBase * slopeRot;
        carBase = glm::rotate(carBase, glm::pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
        carBase = glm::scale(carBase, car.modelScale);
        modelShader.setMat4("model", carBase);
        carModel.draw(modelShader);
        wheelRenderer.draw(modelShader, carBase, car.wheelRoll);

        char title[128];
        std::snprintf(title, sizeof(title),
            "Island Racing  |  Speed: %.1f km/h  |  Time: %.1fs  |  [WASD] Drive  [ESC] Quit",
            car.getSpeedKmh(), elapsedTime);
        glfwSetWindowTitle(window, title);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
