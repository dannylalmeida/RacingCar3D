#include "../common/car.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <GL/glew.h>
#include <algorithm>
#include <cmath>

namespace {
    // ========================================================================
    // CONSTANTES DO CARRO
    // ========================================================================
    
    // Offset de rotação do modelo (ajuste para alinhar o modelo com a direção)
    constexpr float kModelYawOffset = 90.0f;
    
    // Thresholds para movimento e direção
    constexpr float kSpeedThreshold = 0.1f;      // Velocidade mínima para considerar movimento
    constexpr float kSteeringThreshold = 0.01f;  // Ângulo mínimo de direção para considerar viragem
}

// ============================================================================
// CONSTRUTOR E INICIALIZAÇÃO
// ============================================================================

/**
 * Construtor do Car
 * Carrega o modelo OBJ e calcula os bounds locais para colisões
 * @param modelPath Caminho para o ficheiro OBJ do modelo do carro
 */
Car::Car(const std::string& modelPath)
    : position(0.0f, 0.5f, 0.0f), scale(1.0f), rotation(0.0f), velocity(0.0f),
      localMinY(0.0f), localRadius(1.0f), 
      accelerating(false), braking(false), turningLeft(false), turningRight(false),
      reversing(false), 
      speed(0.0f), maxSpeed(25.0f), acceleration(15.0f), maxReverseSpeed(12.0f),
      maxSteerAngle(20.0f), steeringSpeed(45.0f), steeringAngle(0.0f),
      wheelBase(2.5f) {
    
    // Carrega o modelo OBJ
    ObjLoader::loadOBJ(modelPath, meshes);

    // ========================================================================
    // Calcula os bounds locais do modelo (para colisões e posicionamento)
    // ========================================================================
    
    bool hasVertex = false;
    float minY = 0.0f;
    float minX = 0.0f, maxX = 0.0f;
    float minZ = 0.0f, maxZ = 0.0f;
    
    for (const auto& mesh : meshes) {
        for (const auto& v : mesh.vertices) {
            if (!hasVertex) {
                // Primeiro vértice - inicializa os bounds
                minX = maxX = v.position.x;
                minY = v.position.y;
                minZ = maxZ = v.position.z;
                hasVertex = true;
            } else {
                // Expande os bounds
                minX = std::min(minX, v.position.x);
                maxX = std::max(maxX, v.position.x);
                minY = std::min(minY, v.position.y);
                minZ = std::min(minZ, v.position.z);
                maxZ = std::max(maxZ, v.position.z);
            }
        }
    }
    
    if (hasVertex) {
        localMinY = minY;
        // Calcula o raio de colisão como metade da maior dimensão (X ou Z)
        float spanX = maxX - minX;
        float spanZ = maxZ - minZ;
        localRadius = 0.5f * std::max(spanX, spanZ);
    }
}

Car::~Car() {
}

void Car::draw(unsigned int shaderID) const {
    for (const auto& mesh : meshes) {
        mesh.draw(shaderID);
    }
}

// ============================================================================
// ATUALIZAÇÃO DO CARRO
// ============================================================================

/**
 * Atualiza o estado do carro (velocidade, direção, posição)
 * @param deltaTime Tempo decorrido desde a última atualização (em segundos)
 * @param speedMultiplier Multiplicador de velocidade (ex: 0.7 para relva)
 */
void Car::update(float deltaTime, float speedMultiplier) {
    // ========================================================================
    // FASE 1: Gestão de velocidade
    // ========================================================================
    
    // Calcula a velocidade máxima efetiva (aplicando multiplicador)
    float effectiveMaxSpeed = maxSpeed * speedMultiplier;
    
    // Se estiver em terreno difícil (ex: relva), reduz velocidade gradualmente
    if (speedMultiplier < 1.0f && speed > effectiveMaxSpeed) {
        // Reduz velocidade mais rápido quando está acima do limite
        float reductionRate = acceleration * 3.0f;
        speed = glm::max(speed - reductionRate * deltaTime, effectiveMaxSpeed);
    }
    
    // ========================================================================
    // FASE 2: Aceleração/Desaceleração baseada em input
    // ========================================================================
    
    if (accelerating) {
        // Acelera até a velocidade máxima efetiva
        speed = glm::min(speed + acceleration * deltaTime, effectiveMaxSpeed);
    } else if (reversing) {
        // Marcha atrás
        if (speed > 0.0f) {
            // Primeiro para, depois acelera para trás
            speed = glm::max(speed - acceleration * 2.0f * deltaTime, 0.0f);
        } else {
            // Acelera para trás até a velocidade máxima de ré
            speed = glm::max(speed - acceleration * deltaTime, -maxReverseSpeed);
        }
    } else if (braking) {
        // Travagem forte
        if (speed > 0.0f) {
            speed = glm::max(speed - acceleration * 15.0f * deltaTime, 0.0f);
        } else {
            speed = glm::min(speed + acceleration * 15.0f * deltaTime, 0.0f);
        }
    } else {
        // Desaceleração natural (atrito)
        if (speed > 0.0f) {
            speed = glm::max(speed - acceleration * 1.5f * deltaTime, 0.0f);
        } else {
            speed = glm::min(speed + acceleration * 1.5f * deltaTime, 0.0f);
        }
    }

    // ========================================================================
    // FASE 3: Gestão da direção (volante)
    // ========================================================================
    
    if (turningLeft) {
        // Vira para a esquerda
        steeringAngle = glm::max(steeringAngle - steeringSpeed * deltaTime, -maxSteerAngle);
    } else if (turningRight) {
        // Vira para a direita
        steeringAngle = glm::min(steeringAngle + steeringSpeed * deltaTime, maxSteerAngle);
    } else {
        // Retorna o volante à posição central
        float returnRate = steeringSpeed * deltaTime;
        if (steeringAngle > 0.0f) {
            steeringAngle = glm::max(0.0f, steeringAngle - returnRate);
        } else if (steeringAngle < 0.0f) {
            steeringAngle = glm::min(0.0f, steeringAngle + returnRate);
        }
    }

    // ========================================================================
    // FASE 4: Rotação do carro (baseada em física de bicicleta)
    // ========================================================================
    
    // Aplica rotação apenas se houver movimento e direção
    if (std::abs(speed) > kSpeedThreshold && std::abs(steeringAngle) > kSteeringThreshold) {
        float steerRad = glm::radians(steeringAngle);
        // Fórmula de física de bicicleta: taxa de rotação = (velocidade / distância entre eixos) * tan(ângulo)
        float yawRate = (speed / wheelBase) * std::tan(steerRad);
        rotation.y -= glm::degrees(yawRate * deltaTime);
    }

    // ========================================================================
    // FASE 5: Movimento do carro
    // ========================================================================
    
    // Move o carro na direção atual
    glm::vec3 direction = getForward();
    position += direction * speed * deltaTime;
}

// ============================================================================
// FUNÇÕES AUXILIARES
// ============================================================================

/**
 * Calcula o vetor direção para frente do carro
 * @return Vetor normalizado apontando para a direção do carro
 */
glm::vec3 Car::getForward() const {
    float radians = glm::radians(rotation.y);
    glm::vec3 forward = glm::vec3(std::sin(radians), 0.0f, std::cos(radians));
    
    // Proteção contra vetor zero
    if (glm::length(forward) < 1e-4f) {
        return glm::vec3(0.0f, 0.0f, 1.0f); // Direção padrão (frente)
    }
    return glm::normalize(forward);
}

/**
 * Calcula o offset vertical necessário para posicionar o carro no chão
 * @return Offset Y para colocar o carro no chão
 */
float Car::getGroundOffset() const {
    return -localMinY * scale.y;
}

/**
 * Obtém o raio de colisão do carro
 * O raio é ajustado para balancear detecção precisa e evitar falsos positivos
 * @return Raio de colisão do carro
 */
float Car::getCollisionRadius() const {
    float scaleXZ = std::max(scale.x, scale.z);
    // Fator de 0.65 para balancear detecção e falsos positivos
    return localRadius * scaleXZ * 0.65f;
}

/**
 * Para o carro imediatamente (define velocidade para zero)
 */
void Car::stop() {
    speed = 0.0f;
}

/**
 * Calcula a matriz de modelo do carro para renderização
 * Aplica transformações: translação, rotação e escala
 * @return Matriz de modelo 4x4
 */
glm::mat4 Car::getModelMatrix() const {
    glm::mat4 model = glm::mat4(1.0f);
    
    // Aplica transformações na ordem: translação -> rotação -> escala
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.y + kModelYawOffset), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, scale);
    
    return model;
}
