#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <iostream>
#include "stb_image.h"
#include "Shader.h"
#include "Terrain.h"

class Road {
public:
    unsigned int VAO, VBO, EBO, instanceVBO, textureID;
    int amount;

    // ★ 1. 외부(main.cpp)에서 필요한 4개의 값을 모두 직접 인자로 넘겨받습니다.
    void build(float radiusX, float radiusZ, float offsetX, float offsetZ, const Terrain& terrain, int tileCount = 500) {
        amount = tileCount;

        // 1. 도로 정점 및 인덱스 데이터
        float vertices[] = {
             0.5f, 0.0f,  0.5f,   0.0f, 1.0f, 0.0f,   1.0f, 1.0f, //우측 상단
             0.5f, 0.0f, -0.5f,   0.0f, 1.0f, 0.0f,   1.0f, 0.0f, //우측 하단,
            -0.5f, 0.0f, -0.5f,   0.0f, 1.0f, 0.0f,   0.0f, 0.0f, //죄측 하단
            -0.5f, 0.0f,  0.5f,   0.0f, 1.0f, 0.0f,   0.0f, 1.0f  //죄측 상단
        };
        unsigned int indices[] = { 0, 1, 3, 1, 2, 3 };

        // 2. VAO, VBO, EBO 설정
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

        // 3. 인스턴스 행렬 계산
        std::vector<glm::mat4> matrices;

        for (int i = 0; i < amount; i++) {
            glm::mat4 model = glm::mat4(1.0f);

            float t = (float) i / (float)amount * 2.0f * glm::pi<float>();

            // 전달받은 값들로 타원 계산!
            float x = offsetX + sin(t) * radiusX;
            float z = offsetZ + cos(t) * radiusZ;
            
            // glm::vec3 dummyNormal;
            // float SampledY = terrain.getHeight(x, z, dummyNormal);
            
            // if (SampledY < -500.0f || SampledY > 500.0f || std::isnan(SampledY))  {
            //     SampledY = 0.0f;
            // }
            
            // float y = SampledY + 1.2f;
            float y = 40.0f;
            model = glm::translate(model, glm::vec3(x, y, z));

            float dx = radiusX * cos(t);
            float dz = -radiusZ * sin(t);
            float tangentAngle = atan2(dx, dz);

            model = glm::rotate(model, tangentAngle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, glm::vec3(10.0f, 1.0f, 20.0f)); 
            matrices.push_back(model);
        }

        // 4. 인스턴스 VBO 설정
        glGenBuffers(1, &instanceVBO);
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferData(GL_ARRAY_BUFFER, amount * sizeof(glm::mat4), &matrices[0], GL_STATIC_DRAW);

        glBindVertexArray(VAO);

        for (int i = 0; i < 4; i++) {
            glEnableVertexAttribArray(3 + i);
            glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(uintptr_t)(sizeof(glm::vec4) * i));
            glVertexAttribDivisor(3 + i, 1); 
        }
        glBindVertexArray(0);

        // 5. 텍스처 로드 (생략 없이 그대로)
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        int tw, th, tnr;
        unsigned char* tdata = stbi_load("resources/textures/road.jpg", &tw, &th, &tnr, 0);
        if (tdata) {
            GLenum format = (tnr == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, tw, th, 0, format, GL_UNSIGNED_BYTE, tdata);
            glGenerateMipmap(GL_TEXTURE_2D);
        } else {
            std::cerr << "[Road] Failed to load texture!" << std::endl;
        }
        stbi_image_free(tdata);
    }

    void draw(Shader& shader, const glm::mat4& view, const glm::mat4& projection) {
        shader.use();
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        
        glBindVertexArray(VAO);
        glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, amount);
        
        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
};