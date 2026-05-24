#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>
#include <map>

constexpr int TERRAIN_GRID = 256;
constexpr float TERRAIN_WORLD_SIZE = 200.0f;
constexpr float TERRAIN_MAX_HEIGHT = 30.0f;

struct CollisionTriangle {
    glm::vec3 a;
    glm::vec3 b;
    glm::vec3 c;
    glm::vec3 normal;
    float minX;
    float maxX;
    float minZ;
    float maxZ;
};

class Terrain {
public:
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    unsigned int texID = 0;
    unsigned int indexCount = 0;

    std::vector<float> heights;
    int gridW = TERRAIN_GRID;
    int gridH = TERRAIN_GRID;
    std::vector<CollisionTriangle> collisionTriangles;

    float gridSize = 5.0f;
    std::map<std::pair<int, int>, std::vector<CollisionTriangle>> spatialGrid;

    // Legacy image-heightmap builder. The current game uses OBJ collision below.
    bool build(const char* imgPath) {
        int w, h, n;
        stbi_set_flip_vertically_on_load(false);
        unsigned char* data = stbi_load(imgPath, &w, &h, &n, 1);
        if (!data) {
            std::cerr << "[Terrain] Failed: " << imgPath << "\n";
            w = h = TERRAIN_GRID;
            data = new unsigned char[w * h]();
        }

        gridW = TERRAIN_GRID;
        gridH = TERRAIN_GRID;
        heights.resize(gridW * gridH);

        std::vector<float> verts;
        std::vector<unsigned int> idxs;

        for (int row = 0; row < gridH; ++row) {
            for (int col = 0; col < gridW; ++col) {
                int ix = static_cast<int>((float)col / (gridW - 1) * (w - 1));
                int iy = static_cast<int>((float)row / (gridH - 1) * (h - 1));
                float bright = data[iy * w + ix] / 255.0f;
                float height = bright * TERRAIN_MAX_HEIGHT;
                heights[row * gridW + col] = height;

                float x = ((float)col / (gridW - 1) - 0.5f) * TERRAIN_WORLD_SIZE;
                float z = ((float)row / (gridH - 1) - 0.5f) * TERRAIN_WORLD_SIZE;
                float u = (float)col / (gridW - 1);
                float v = (float)row / (gridH - 1);
                verts.insert(verts.end(), { x, height, z, 0.0f, 1.0f, 0.0f, u, v });
            }
        }

        auto getH = [&](int r, int c) -> float {
            r = glm::clamp(r, 0, gridH - 1);
            c = glm::clamp(c, 0, gridW - 1);
            return heights[r * gridW + c];
        };
        float step = TERRAIN_WORLD_SIZE / (gridW - 1);
        for (int row = 0; row < gridH; ++row) {
            for (int col = 0; col < gridW; ++col) {
                glm::vec3 nor = glm::normalize(glm::vec3(
                    getH(row, col - 1) - getH(row, col + 1),
                    2.0f * step,
                    getH(row - 1, col) - getH(row + 1, col)
                ));
                int base = (row * gridW + col) * 8;
                verts[base + 3] = nor.x;
                verts[base + 4] = nor.y;
                verts[base + 5] = nor.z;
            }
        }

        for (int row = 0; row < gridH - 1; ++row) {
            for (int col = 0; col < gridW - 1; ++col) {
                unsigned int tl = row * gridW + col;
                unsigned int tr = tl + 1;
                unsigned int bl = (row + 1) * gridW + col;
                unsigned int br = bl + 1;
                idxs.insert(idxs.end(), { tl, bl, tr, tr, bl, br });
            }
        }
        indexCount = static_cast<unsigned int>(idxs.size());
        stbi_image_free(data);

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idxs.size() * sizeof(unsigned int), idxs.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);

        int tw, th, tn;
        stbi_set_flip_vertically_on_load(true);
        unsigned char* td = stbi_load(imgPath, &tw, &th, &tn, 0);
        if (td) {
            GLenum fmt = (tn == 4) ? GL_RGBA : GL_RGB;
            glGenTextures(1, &texID);
            glBindTexture(GL_TEXTURE_2D, texID);
            glTexImage2D(GL_TEXTURE_2D, 0, fmt, tw, th, 0, fmt, GL_UNSIGNED_BYTE, td);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            stbi_image_free(td);
        }
        return true;
    }

    // Build high-detail collision from the visible island model.
    bool buildCollisionFromObj(const std::string& objPath, float scale) {
        collisionTriangles.clear();
        spatialGrid.clear();
        std::ifstream file(objPath);
        if (!file) {
            std::cerr << "[Terrain] Failed to open collision OBJ: " << objPath << "\n";
            return false;
        }

        std::vector<glm::vec3> vertices;
        std::string line;
        while (std::getline(file, line)) {
            if (line.rfind("v ", 0) == 0) {
                std::istringstream ss(line.substr(2));
                glm::vec3 v;
                ss >> v.x >> v.y >> v.z;
                vertices.push_back(v * scale);
            } else if (line.rfind("f ", 0) == 0) {
                std::istringstream ss(line.substr(2));
                std::vector<int> faceIndices;
                std::string token;
                while (ss >> token) {
                    faceIndices.push_back(parseObjIndex(token, static_cast<int>(vertices.size())));
                }
                for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                    addCollisionTriangle(vertices[faceIndices[0]], vertices[faceIndices[i]], vertices[faceIndices[i + 1]]);
                }
            }
        }

        std::cout << "[Terrain] Loaded " << collisionTriangles.size() << " collision triangles\n";
        return !collisionTriangles.empty();
    }

    float getHeight(float x, float z, glm::vec3& outNormal) const {
        float h = 0.0f;
        if (sampleCollisionHeight(x, z, h, outNormal)) {
            return h;
        }
        return getNearestCollisionHeight(x, z, outNormal);
    }

    void draw(const Shader& shader) const {
        glm::mat4 model = glm::mat4(1.0f);
        shader.setMat4("model", model);
        shader.setInt("material.texture_diffuse1", 0);
        shader.setInt("material.texture_specular1", 1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texID);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texID);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

private:
    static int parseObjIndex(const std::string& token, int vertexCount) {
        size_t slash = token.find('/');
        int idx = std::stoi(token.substr(0, slash));
        return idx < 0 ? vertexCount + idx : idx - 1;
    }

    void addCollisionTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c) {
        glm::vec3 n = glm::cross(b - a, c - a);
        if (glm::length(n) < 0.000001f) {
            return;
        }
        n = glm::normalize(n);
        if (n.y < 0.0f) {
            n = -n;
        }

        CollisionTriangle tri;
        tri.a = a;
        tri.b = b;
        tri.c = c;
        tri.normal = n;
        tri.minX = std::min({ a.x, b.x, c.x });
        tri.maxX = std::max({ a.x, b.x, c.x });
        tri.minZ = std::min({ a.z, b.z, c.z });
        tri.maxZ = std::max({ a.z, b.z, c.z });
        // Calculate Grid index -> Triangle
        int minCellX = static_cast<int>(std::floor(tri.minX / gridSize));
        int maxCellX = static_cast<int>(std::floor(tri.maxX / gridSize));
        int minCellZ = static_cast<int>(std::floor(tri.minZ / gridSize));
        int maxCellZ = static_cast<int>(std::floor(tri.maxZ / gridSize));

        for (int cx = minCellX; cx <= maxCellX; ++cx){
            for (int cz = minCellZ; cz <= maxCellZ; ++cz){
                spatialGrid[{cx, cz}].push_back(tri);
            }
        }

        collisionTriangles.push_back(tri);
    }

    static bool pointInTriangleXZ(float x, float z, const CollisionTriangle& tri) {
        glm::vec2 p(x, z);
        glm::vec2 a(tri.a.x, tri.a.z);
        glm::vec2 b(tri.b.x, tri.b.z);
        glm::vec2 c(tri.c.x, tri.c.z);
        glm::vec2 v0 = c - a;
        glm::vec2 v1 = b - a;
        glm::vec2 v2 = p - a;
        float dot00 = glm::dot(v0, v0);
        float dot01 = glm::dot(v0, v1);
        float dot02 = glm::dot(v0, v2);
        float dot11 = glm::dot(v1, v1);
        float dot12 = glm::dot(v1, v2);
        float denom = dot00 * dot11 - dot01 * dot01;
        if (std::abs(denom) < 0.000001f) {
            return false;
        }
        float invDenom = 1.0f / denom;
        float u = (dot11 * dot02 - dot01 * dot12) * invDenom;
        float v = (dot00 * dot12 - dot01 * dot02) * invDenom;
        return u >= -0.0001f && v >= -0.0001f && u + v <= 1.0001f;
    }

    bool sampleCollisionHeight(float x, float z, float& outHeight, glm::vec3& outNormal) const {
        // 현 자동차의 좌표 위치 인덱스
        int cx = static_cast<int>(std::floor(x / gridSize));
        int cz = static_cast<int>(std::floor(z / gridSize));

        //해당 칸에 등록된 삼각형이 없으면 바로 종료 할수 있도록.?
        auto it = spatialGrid.find({cx, cz});
        if (it == spatialGrid.end()) return false;

        bool found = false;
        float bestHeight = -std::numeric_limits<float>::infinity();
        glm::vec3 bestNormal(0.0f, 1.0f, 0.0f);

        for (const auto& tri : it->second) {
            if (x < tri.minX || x > tri.maxX || z < tri.minZ || z > tri.maxZ) {
                continue;
            }
            if (std::abs(tri.normal.y) < 0.0001f || !pointInTriangleXZ(x, z, tri)) {
                continue;
            }

            float y = tri.a.y - (tri.normal.x * (x - tri.a.x) + tri.normal.z * (z - tri.a.z)) / tri.normal.y;
            if (!found || y > bestHeight) {
                found = true;
                bestHeight = y;
                bestNormal = tri.normal;
            }
        }

        if (found) {
            outHeight = bestHeight;
            outNormal = bestNormal;
        }
        return found;
    }

    float getNearestCollisionHeight(float x, float z, glm::vec3& outNormal) const {
        float bestDist = std::numeric_limits<float>::infinity();
        float bestHeight = 0.0f;
        glm::vec3 bestNormal(0.0f, 1.0f, 0.0f);

        for (const auto& tri : collisionTriangles) {
            std::array<glm::vec3, 3> points = { tri.a, tri.b, tri.c };
            for (const glm::vec3& p : points) {
                float dx = x - p.x;
                float dz = z - p.z;
                float dist = dx * dx + dz * dz;
                if (dist < bestDist) {
                    bestDist = dist;
                    bestHeight = p.y;
                    bestNormal = tri.normal;
                }
            }
        }

        outNormal = bestNormal;
        return bestHeight;
    }
};

// Optional debug water plane. The normal scene uses skybox water and discards
// blue/black ocean texels from the island mesh instead.
class WaterPlane {
public:
    unsigned int VAO = 0;
    unsigned int VBO = 0;

    void build(float size = 500.0f) {
        float s = size * 0.5f;
        float verts[] = {
            -s, 0.0f, -s, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
             s, 0.0f, -s, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
             s, 0.0f,  s, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
            -s, 0.0f, -s, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
             s, 0.0f,  s, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
            -s, 0.0f,  s, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);
    }
};
