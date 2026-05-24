// #define STB_IMAGE_IMPLEMENTATION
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

#include "include/Shader.h"
#include "include/Camera.h"
#include "include/Model.h"
#include "include/Car.h"
#include "include/Skybox.h"
#include "include/Terrain.h"
#include "include/road.h"

// -------------------------------------------------------------------
// 1. 전역 설정 (Settings)
// -------------------------------------------------------------------
constexpr int SCR_WIDTH = 1920;
constexpr int SCR_HEIGHT = 1080;
constexpr float ASPECT = (float)SCR_WIDTH / (float)SCR_HEIGHT;

void framebuffer_size_callback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}

void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }
}

float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
Camera camera;

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }

    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos; // Y축은 위가 플러스이므로 반대로 계산
    lastX = (float)xpos;
    lastY = (float)ypos;

    // Camera 객체의 ProcessMouseMovement 함수 호출 (Camera.h에 구현 필요)
    camera.ProcessMouseMovement(xoffset, yoffset);
}



// -------------------------------------------------------------------
// 2. 초기화 도우미 함수 (Init Helper)
// -------------------------------------------------------------------
GLFWwindow* initOpenGLWindow() {
    if (glfwInit() == GLFW_FALSE) return nullptr;
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // MSAA * 4

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Island Racing", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return nullptr;
    }
    
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwSetCursorPosCallback(window, mouse_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        return nullptr;
    }
    return window;
}


// -------------------------------------------------------------------
// 3. 메인 함수 (Main Loop)
// -------------------------------------------------------------------
int main(int argc, char** argv) {
    // 3-1. 작업 경로 설정
    if (argc > 0) {
        std::filesystem::path exePath(argv[0]);
        if (exePath.has_parent_path()) {
            std::filesystem::current_path(exePath.parent_path());
        }
    }

    // 3-2. OpenGL 및 창 초기화
    GLFWwindow* window = initOpenGLWindow();
    if (!window) return -1;

    // 3-3. OpenGL 상태 설정
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glFrontFace(GL_CCW);
    
    // 3-4. 에셋(셰이더, 모델, 텍스처) 로드
    Shader modelShader("shaders/model.vs", "shaders/model.fs");
    Shader skyboxShader("shaders/skybox.vs", "shaders/skybox.fs");
    Shader roadShader("shaders/road.vs", "shaders/road.fs");

    Model carModel("resources/models/car/car.obj");
    Model islandModel("resources/models/island/island.obj");

    std::vector<std::string> skyFaces = {
        "resources/textures/skybox/right.jpg", "resources/textures/skybox/left.jpg",
        "resources/textures/skybox/top.jpg", "resources/textures/skybox/bottom.jpg",
        "resources/textures/skybox/front.jpg", "resources/textures/skybox/back.jpg"
    };
    Skybox skybox(skyFaces);

    // 3-5. 지형 및 오브젝트 세팅
    constexpr float islandScale = 0.02f;
    Terrain terrain;
    terrain.buildCollisionFromObj("resources/models/island/island.obj", islandScale);
    
    // 도로 크기 및 위치 상위 설정 (루프 안에서 반복 계산되지 않도록 빼냄)
    float roadOffsetX = 50.0f;
    float roadOffsetZ = -10.0f;
    float radiusX = 14000.0f * islandScale;
    float radiusZ = 7000.0f * islandScale;
    // float trackRadius = 10000.0f * islandScale; 9

    Road track;
    track.build(radiusX, radiusZ, roadOffsetX, roadOffsetZ, terrain, 500);

    Car car;
    WheelRenderer wheelRenderer;
    wheelRenderer.build();
    float skyHeight = 40.0f;
    
    car.position = glm::vec3(roadOffsetX, skyHeight + 10.0f, roadOffsetZ + radiusZ);

    // 3-6. 환경 변수 세팅
    glm::vec3 lightDir(-0.58f, -0.78f, -0.22f);
    glm::vec3 lightColor(1.0f, 0.94f, 0.82f);
    glm::vec3 groundNormal(0.0f, 1.0f, 0.0f);
    
    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
    float elapsedTime = 0.0f;

    // ===================================================================
    // 4. 메인 렌더링 루프
    // ===================================================================
    while (!glfwWindowShouldClose(window)) {
        // [A] 시간 계산 (Time Update)
        float cur = (float)glfwGetTime();
        deltaTime = std::min(cur - lastFrame, 0.05f);
        lastFrame = cur;
        elapsedTime += deltaTime;
        // ---------------------------------------------------------------
        // [B] 논리 & 물리 업데이트 (Physics & Logic)
        // ---------------------------------------------------------------
        car.processInput(window, deltaTime);

        // 1) 자동차 높이 판정 (지형 vs 도로)
        glm::vec3 sampledNormal;
        float terrainHeight = terrain.getHeight(car.position.x, car.position.z, sampledNormal);
        
        float dx = car.position.x - roadOffsetX;
        float dz = car.position.z - roadOffsetZ;
        float ellipseValue = (dx * dx) / (radiusX * radiusX) + (dz * dz) / (radiusZ * radiusZ);
        
        float skyHeight = 40.0f;

        bool onRoad = (ellipseValue > 0.85f && ellipseValue < 1.15f);
        bool insideIsland = (ellipseValue <= 0.85f);

        if (!onRoad && insideIsland) {
            // 차를 진행 방향의 반대(뒤)로 살짝 이동시켜 섬 안에 파고드는 것을 방지
            car.position -= car.getForward() * (car.speed * deltaTime);
            car.speed *= 0.5f; // 충돌 시 속도 감소

            dx = car.position.x - roadOffsetX;
            dz = car.position.z - roadOffsetZ;
            ellipseValue = (dx * dx) / (radiusX * radiusX) + (dz * dz) / (radiusZ * radiusZ);
            onRoad = (ellipseValue > 0.8f && ellipseValue < 1.2f);
        }

        float targetY = terrainHeight + 0.025f; 
        glm::vec3 targetNormal = sampledNormal;

        if (onRoad) {
            targetY = skyHeight + 0.025f;                 
            targetNormal = glm::vec3(0.0f, 1.0f, 0.0f);   
        }

        // 부드러운 높이 전환 (서스펜션 느낌)
        float rideBlend = glm::clamp(10.0f * deltaTime, 0.0f, 1.0f);
        car.position.y = glm::mix(car.position.y, targetY, rideBlend);
        if (car.position.y < terrainHeight + 0.025f) car.position.y = terrainHeight + 0.025f; // 땅 파고들기 방지

        // 2) 자동차 기울기(Slope) 계산
        groundNormal = glm::normalize(glm::mix(groundNormal, targetNormal, glm::clamp(6.0f * deltaTime, 0.0f, 1.0f)));
        glm::vec3 fwd = car.getForward();
        glm::vec3 right = glm::normalize(glm::cross(fwd, groundNormal));
        if (glm::length(right) < 0.001f) right = glm::vec3(1.0f, 0.0f, 0.0f);
        glm::vec3 adjustedFwd = glm::normalize(glm::cross(groundNormal, right));

        glm::mat4 slopeRot(
            glm::vec4(right, 0.0f),
            glm::vec4(groundNormal, 0.0f),
            glm::vec4(-adjustedFwd, 0.0f),
            glm::vec4(0.0f, 0.0f, 0.0f, 1.0f)
        );

        // 3) 카메라 업데이트
        camera.update(car.getPosition(), car.getYaw(), deltaTime);

        // ---------------------------------------------------------------
        // [C] 화면 그리기 (Rendering)
        // ---------------------------------------------------------------
        glClearColor(0.1f, 0.15f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 projection = camera.getProjectionMatrix(ASPECT);

        // 1) 스카이박스 (배경)
        skybox.draw(skyboxShader, view, projection);
        
        // 2) 섬 및 자동차 그리기 준비 (modelShader)
        modelShader.use();
        modelShader.setMat4("view", view);
        modelShader.setMat4("projection", projection);
        modelShader.setVec3("lightDir", glm::normalize(lightDir));
        modelShader.setVec3("lightColor", lightColor);
        modelShader.setVec3("viewPos", camera.position);

        // 2-1) 섬 그리기
        modelShader.setBool("discardBlue", true);
        modelShader.setFloat("discardSeaBelowY", 0.03f);
        modelShader.setFloat("shininess", 28.0f);
        modelShader.setFloat("ambientStrength", 0.42f);
        modelShader.setFloat("diffuseStrength", 0.85f);
        modelShader.setFloat("specularStrength", 0.08f);
        // 2-2) 안개 설정
        modelShader.setVec3("fogColor", glm::vec3(0.1f, 0.15f, 0.2f));
        modelShader.setFloat("fogNear", 500.0f);
        modelShader.setFloat("fogFar", 2000.0f);

        glm::mat4 islandMat = glm::scale(glm::mat4(1.0f), glm::vec3(islandScale));
        modelShader.setMat4("model", islandMat);
        islandModel.draw(modelShader);

        // 2-2) 자동차 그리기 (재질 복구)
        modelShader.setBool("discardBlue", false);
        modelShader.setFloat("discardSeaBelowY", -1000.0f);
        modelShader.setFloat("shininess", 96.0f);
        modelShader.setFloat("ambientStrength", 0.34f);
        
        glm::mat4 carBase = glm::mat4(1.0f);
        carBase = glm::translate(carBase, car.getPosition());
        carBase = carBase * slopeRot;
        carBase = glm::rotate(carBase, glm::pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
        carBase = glm::scale(carBase, car.modelScale);
        
        modelShader.setMat4("model", carBase);
        carModel.draw(modelShader);

        // 2-3) 바퀴 그리기
        wheelRenderer.draw(modelShader, carBase, car.wheelRoll);

        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -1.0f);
        // 3) 도로 인스턴싱 (가장 마지막에 렌더링하고 상태 리셋)
        track.draw(roadShader, view, projection);
        
        glDisable(GL_POLYGON_OFFSET_FILL);
        for (int i = 0; i < 4; i++) {
            glVertexAttribDivisor(3 + i, 0);
            glDisableVertexAttribArray(3 + i);
        }
        // ---------------------------------------------------------------
        // [D] UI 업데이트 및 버퍼 스왑
        // ---------------------------------------------------------------
        char title[128];
        std::snprintf(title, sizeof(title),
            "Island Racing  |  Speed: %.1f km/h  |  Time: %.1fs  |  x : %.1f, z : %.1f",
            car.getSpeedKmh(), elapsedTime, car.position.x, car.position.z);
        glfwSetWindowTitle(window, title);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 5. 종료 처리
    glfwTerminate();
    return 0;
}