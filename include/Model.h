#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// #ifndef STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
// #endif
#include "Shader.h"

#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
    glm::vec3 Tangent;
    glm::vec3 Bitangent;
};

struct Texture {
    unsigned int id;
    std::string type;
    std::string path;
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    unsigned int VAO{}, VBO{}, EBO{};

    Mesh(std::vector<Vertex> v, std::vector<unsigned int> i, std::vector<Texture> t)
        : vertices(std::move(v)), indices(std::move(i)), textures(std::move(t)) {
        setupMesh();
    }

    void draw(const Shader& shader) const {
        unsigned int diffN = 1;
        unsigned int specN = 1;
        unsigned int normN = 1;
        for (unsigned int i = 0; i < textures.size(); ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            std::string number;
            std::string name = textures[i].type;
            if (name == "texture_diffuse") {
                number = std::to_string(diffN++);
            } else if (name == "texture_specular") {
                number = std::to_string(specN++);
            } else if (name == "texture_normal") {
                number = std::to_string(normN++);
            }
            shader.setInt(("material." + name + number).c_str(), static_cast<int>(i));
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
        }
        glActiveTexture(GL_TEXTURE0);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

private:
    void setupMesh() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Tangent));
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Bitangent));

        glBindVertexArray(0);
    }
};

inline unsigned int textureFromFile(const std::string& path, bool gamma = false) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int w, h, nrComp;
    // Assimp already flips UVs, so keep the file pixels in their original orientation.
    stbi_set_flip_vertically_on_load(false);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &nrComp, 0);
    if (data) {
        GLenum srcFormat = GL_RED;
        GLenum internalFormat = GL_RED;
        if (nrComp == 3) {
            srcFormat = GL_RGB;
            internalFormat = gamma ? GL_SRGB : GL_RGB;
        } else if (nrComp == 4) {
            srcFormat = GL_RGBA;
            internalFormat = gamma ? GL_SRGB_ALPHA : GL_RGBA;
        }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, srcFormat, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -0.2f);
        stbi_image_free(data);
    } else {
        std::cerr << "[Texture] Failed to load: " << path << "\n";
        stbi_image_free(data);
    }
    return textureID;
}

class Model {
public:
    std::vector<Mesh> meshes;
    std::string directory;
    std::unordered_map<std::string, Texture> texturesLoaded;

    explicit Model(const std::string& path) {
        loadModel(path);
    }

    void draw(const Shader& shader) const {
        for (const auto& mesh : meshes) {
            mesh.draw(shader);
        }
    }

private:
    void loadModel(const std::string& path) {
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(
            path,
            aiProcess_Triangulate | aiProcess_GenSmoothNormals |
            aiProcess_FlipUVs | aiProcess_CalcTangentSpace
        );
        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
            std::cerr << "[Assimp] " << importer.GetErrorString() << "\n";
            return;
        }
        directory = path.substr(0, path.find_last_of('/'));
        processNode(scene->mRootNode, scene);
    }

    void processNode(aiNode* node, const aiScene* scene) {
        for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
            meshes.push_back(processMesh(scene->mMeshes[node->mMeshes[i]], scene));
        }
        for (unsigned int i = 0; i < node->mNumChildren; ++i) {
            processNode(node->mChildren[i], scene);
        }
    }

    Mesh processMesh(aiMesh* mesh, const aiScene* scene) {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            Vertex v;
            v.Position = { mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };
            v.Normal = mesh->HasNormals()
                ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z)
                : glm::vec3(0.0f);
            v.TexCoords = mesh->mTextureCoords[0]
                ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y)
                : glm::vec2(0.0f);
            v.Tangent = glm::vec3(0.0f);
            v.Bitangent = glm::vec3(0.0f);
            if (mesh->HasTangentsAndBitangents()) {
                v.Tangent = { mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z };
                v.Bitangent = { mesh->mBitangents[i].x, mesh->mBitangents[i].y, mesh->mBitangents[i].z };
            }
            vertices.push_back(v);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
            const aiFace& face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; ++j) {
                indices.push_back(face.mIndices[j]);
            }
        }

        if (mesh->mMaterialIndex >= 0) {
            aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];
            auto diffuse = loadMaterialTextures(mat, aiTextureType_DIFFUSE, "texture_diffuse");
            auto specular = loadMaterialTextures(mat, aiTextureType_SPECULAR, "texture_specular");
            auto normal = loadMaterialTextures(mat, aiTextureType_HEIGHT, "texture_normal");
            textures.insert(textures.end(), diffuse.begin(), diffuse.end());
            textures.insert(textures.end(), specular.begin(), specular.end());
            textures.insert(textures.end(), normal.begin(), normal.end());
        }

        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName) {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); ++i) {
            aiString str;
            mat->GetTexture(type, i, &str);
            std::string texPath = directory + "/" + str.C_Str();
            if (texturesLoaded.count(texPath)) {
                textures.push_back(texturesLoaded[texPath]);
            } else {
                Texture tex;
                tex.id = textureFromFile(texPath);
                tex.type = typeName;
                tex.path = texPath;
                textures.push_back(tex);
                texturesLoaded[texPath] = tex;
            }
        }
        return textures;
    }
};
