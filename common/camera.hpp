#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

class Camera {
public:
    Camera(glm::vec3 position, glm::vec3 target, glm::vec3 up);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float width, float height) const;

    void setPosition(const glm::vec3& pos) { position = pos; }
    void setTarget(const glm::vec3& tgt) { target = tgt; }
    void setFOV(float fov) { this->fov = fov; }
    void setNear(float n) { nearPlane = n; }
    void setFar(float f) { farPlane = f; }

    glm::vec3 getPosition() const { return position; }
    glm::vec3 getTarget() const { return target; }
    float getFOV() const { return fov; }

private:
    glm::vec3 position;
    glm::vec3 target;
    glm::vec3 up;
    float fov;
    float nearPlane;
    float farPlane;
};
