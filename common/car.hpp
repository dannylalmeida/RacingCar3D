#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "objloader.hpp"

class Car {
public:
    Car(const std::string& modelPath);
    ~Car();

    void draw(unsigned int shaderID) const;
    void setPosition(const glm::vec3& pos) { position = pos; }
    void setScale(const glm::vec3& s) { scale = s; }
    void setRotation(const glm::vec3& r) { rotation = r; }
    void update(float deltaTime, float speedMultiplier = 1.0f);

    glm::vec3 getPosition() const { return position; }
    glm::vec3 getRotation() const { return rotation; }
    glm::vec3 getScale() const { return scale; }
    glm::vec3 getForward() const;
    glm::mat4 getModelMatrix() const;
    int getMeshCount() const { return meshes.size(); }
    float getGroundOffset() const;
    float getCollisionRadius() const;
    float getSpeed() const { return speed; } // Para HUD
    void stop();

    // Physics/Input
    void setAccelerating(bool acc) { accelerating = acc; }
    void setBraking(bool brk) { braking = brk; }
    void setTurningLeft(bool left) { turningLeft = left; }
    void setTurningRight(bool right) { turningRight = right; }
    void setReversing(bool rev) { reversing = rev; }
    void setMaxSpeed(float value) { maxSpeed = value; }
    void setAcceleration(float value) { acceleration = value; }

private:
    std::vector<Mesh> meshes;
    glm::vec3 position;
    glm::vec3 scale;
    glm::vec3 rotation;
    glm::vec3 velocity;
    float localMinY;
    float localRadius;

    bool accelerating;
    bool braking;
    bool turningLeft;
    bool turningRight;
    bool reversing;

    float speed;
    float maxSpeed;
    float acceleration;
    float maxReverseSpeed;
    float maxSteerAngle;
    float steeringSpeed;
    float steeringAngle;
    float wheelBase;
};
