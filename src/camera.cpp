#include "../common/camera.hpp"

Camera::Camera(glm::vec3 position, glm::vec3 target, glm::vec3 up)
    : position(position), target(target), up(glm::normalize(up)), fov(45.0f), nearPlane(0.1f), farPlane(50000.0f) {
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position, target, up);
}

glm::mat4 Camera::getProjectionMatrix(float width, float height) const {
    float aspect = (height > 0) ? width / height : 1.0f;
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}
