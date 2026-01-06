#pragma once

#include <glm/glm.hpp>

/**
 * Classe utilitária para detecção de colisões
 * Fornece funções estáticas para verificar colisões entre formas geométricas básicas
 */
class Collision {
public:
    /**
     * Verifica se duas esferas estão colidindo
     * @param pos1 Posição do centro da primeira esfera
     * @param radius1 Raio da primeira esfera
     * @param pos2 Posição do centro da segunda esfera
     * @param radius2 Raio da segunda esfera
     * @return true se as esferas estão colidindo
     */
    static bool sphereToSphere(
        glm::vec3 pos1, float radius1,
        glm::vec3 pos2, float radius2
    );

    /**
     * Verifica se uma esfera está colidindo com um AABB (Axis-Aligned Bounding Box)
     * @param spherePos Posição do centro da esfera
     * @param radius Raio da esfera
     * @param boxMin Canto mínimo do AABB
     * @param boxMax Canto máximo do AABB
     * @return true se a esfera está colidindo com o AABB
     */
    static bool sphereToBox(
        glm::vec3 spherePos, float radius,
        glm::vec3 boxMin, glm::vec3 boxMax
    );
};
