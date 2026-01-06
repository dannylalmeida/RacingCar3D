#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>
#include "objloader.hpp"

class Track {
public:
    Track(const std::string& modelPath);
    ~Track();

    void draw(unsigned int shaderID) const;
    void setPosition(const glm::vec3& pos) { position = pos; }
    void setScale(const glm::vec3& s) { scale = s; }
    void setRotation(const glm::vec3& r) { rotation = r; }

    glm::vec3 getPosition() const { return position; }
    float getMaxY() const { return boundsMax.y; }
    float getMinY() const { return boundsMin.y; }
    float getAvgY() const { return avgY; }
    bool getHeightAt(float x, float z, float& outY) const;
    bool getGroundHeightAt(float x, float z, float& outY) const;
    bool getMaterialAt(float x, float z, std::string& outMaterial) const;   // Serve para obter o material da pista em um ponto específico
    float getFinishLineZWorld() const;
    bool resolveCollisions(glm::vec3& position, float radius, std::string* outMaterial) const;
    bool checkFinishLineCrossing(const glm::vec3& position, const glm::vec3& previousPosition) const;
    glm::mat4 getModelMatrix() const;
    int getMeshCount() const { return meshes.size(); }

private:
    struct AABB {
        glm::vec3 min;
        glm::vec3 max;
        float shrink;
        std::string materialName;
    };

    std::vector<Mesh> meshes;
    glm::vec3 position;
    glm::vec3 scale;
    glm::vec3 rotation;
    glm::vec3 boundsMin;
    glm::vec3 boundsMax;
    float avgY;
    std::vector<AABB> obstacleBoxes;
    
    // Finish line
    float finishLineZ;
};
