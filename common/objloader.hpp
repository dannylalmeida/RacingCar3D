#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <GL/glew.h>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::string materialName;
    unsigned int textureID;
    glm::vec3 baseColor;
    bool hasTexture;
    glm::vec2 uvScale;
    unsigned int metallicID;
    unsigned int roughnessID;
    bool hasMetallic;
    bool hasRoughness;
    bool alphaTest;
    float alphaCutoff;
    unsigned int VAO, VBO, EBO;

    Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID);
    Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID,
         const glm::vec3& color, bool textured);
    Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID,
         const glm::vec3& color, bool textured, const glm::vec2& uvScale);
    Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID,
         const glm::vec3& color, bool textured, const glm::vec2& uvScale,
         unsigned int metallicTexID, bool hasMetallicTex,
         unsigned int roughnessTexID, bool hasRoughnessTex,
         bool alphaTestEnabled, float alphaCutoffValue);
    ~Mesh();
    
    // Move constructor and assignment
    Mesh(Mesh&& other) noexcept 
        : vertices(std::move(other.vertices)), 
          indices(std::move(other.indices)), 
          materialName(std::move(other.materialName)),
          textureID(other.textureID),
          baseColor(other.baseColor),
          hasTexture(other.hasTexture),
          uvScale(other.uvScale),
          metallicID(other.metallicID),
          roughnessID(other.roughnessID),
          hasMetallic(other.hasMetallic),
          hasRoughness(other.hasRoughness),
          alphaTest(other.alphaTest),
          alphaCutoff(other.alphaCutoff),
          VAO(other.VAO), VBO(other.VBO), EBO(other.EBO) {
        other.VAO = 0;
        other.VBO = 0;
        other.EBO = 0;
    }
    
    Mesh& operator=(Mesh&& other) noexcept {
        if (this != &other) {
            if (VAO != 0) glDeleteVertexArrays(1, &VAO);
            if (VBO != 0) glDeleteBuffers(1, &VBO);
            if (EBO != 0) glDeleteBuffers(1, &EBO);
            
            vertices = std::move(other.vertices);
            indices = std::move(other.indices);
            materialName = std::move(other.materialName);
            textureID = other.textureID;
            baseColor = other.baseColor;
            hasTexture = other.hasTexture;
            uvScale = other.uvScale;
            metallicID = other.metallicID;
            roughnessID = other.roughnessID;
            hasMetallic = other.hasMetallic;
            hasRoughness = other.hasRoughness;
            alphaTest = other.alphaTest;
            alphaCutoff = other.alphaCutoff;
            VAO = other.VAO;
            VBO = other.VBO;
            EBO = other.EBO;
            
            other.VAO = 0;
            other.VBO = 0;
            other.EBO = 0;
        }
        return *this;
    }
    
    // Delete copy operations
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    
    void draw(unsigned int shaderID) const;

private:
    void setupMesh();
};

class ObjLoader {
public:
    static void loadOBJ(const std::string& filename, std::vector<Mesh>& meshes);

private:
    struct Material {
        glm::vec3 ambient;
        glm::vec3 diffuse;
        glm::vec3 specular;
        float shininess;
        std::string texturePath;
        unsigned int textureID;
    };
};
