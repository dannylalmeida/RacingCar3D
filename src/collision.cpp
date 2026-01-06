#include "../common/collision.hpp"
#include <cmath>

namespace {
    // Tolerância numérica para comparações de ponto flutuante
    constexpr float EPSILON = 1e-6f;
}

// ============================================================================
// COLISÃO ESFERA-ESFERA
// ============================================================================

/**
 * Verifica se duas esferas estão colidindo
 * @param pos1 Posição do centro da primeira esfera
 * @param radius1 Raio da primeira esfera
 * @param pos2 Posição do centro da segunda esfera
 * @param radius2 Raio da segunda esfera
 * @return true se as esferas estão colidindo
 */
bool Collision::sphereToSphere(glm::vec3 pos1, float radius1, glm::vec3 pos2, float radius2) {
    // Calcula a distância entre os centros das esferas
    float distance = glm::length(pos1 - pos2);
    
    // As esferas colidem se a distância é menor que a soma dos raios
    return distance < (radius1 + radius2);
}

// ============================================================================
// COLISÃO ESFERA-AABB (Axis-Aligned Bounding Box)
// ============================================================================

/**
 * Verifica se uma esfera está colidindo com um AABB (caixa alinhada aos eixos)
 * @param spherePos Posição do centro da esfera
 * @param radius Raio da esfera
 * @param boxMin Canto mínimo do AABB
 * @param boxMax Canto máximo do AABB
 * @return true se a esfera está colidindo com o AABB
 */
bool Collision::sphereToBox(glm::vec3 spherePos, float radius, glm::vec3 boxMin, glm::vec3 boxMax) {
    // Encontra o ponto mais próximo da esfera dentro do AABB
    glm::vec3 closest = glm::clamp(spherePos, boxMin, boxMax);
    
    // Calcula a distância do centro da esfera ao ponto mais próximo
    float distance = glm::length(spherePos - closest);
    
    // A esfera colide se a distância é menor que o raio
    return distance < radius;
}
