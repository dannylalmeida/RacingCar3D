#include "../common/track.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <GL/glew.h>
#include <cmath>
#include <limits>
#include <string>
#include <cctype>
#include <algorithm>
#include <unordered_map>

namespace {
// ============================================================================
// CONSTANTES DE COLISÃO
// ============================================================================

// Zonas de exclusão - áreas onde objetos não devem causar colisões
// Estas zonas são usadas para evitar falsos positivos em áreas problemáticas
struct ExclusionZone {
    float minX, maxX;
    float minZ, maxZ;
};

const ExclusionZone exclusionZones[] = {
    {-14.0f, -13.0f, -13.0f, -11.0f},  // Zona problemática em (-13.62, -12.18)
    {-13.0f, -12.0f, -11.0f, -9.0f},   // Zona problemática em (-12.67, -10.16)
};

// Constantes de altura para verificação de colisões
constexpr float CAR_HEIGHT = 1.0f;              // Altura total do carro (chão ao topo)
constexpr float CAR_BASE_OFFSET = 0.3f;         // Offset da base do carro (rodas)
constexpr float HEIGHT_TOLERANCE = 2.5f;         // Tolerância para objetos altos/baixos
constexpr float BARRIER_HEIGHT_TOLERANCE = 0.5f; // Tolerância específica para barreiras

// Fatores de redução (shrink) para diferentes tipos de obstáculos
constexpr float SHRINK_SMALL_OBJECTS = 0.2f;    // Postes, pilares, lâmpadas
constexpr float SHRINK_POSTER = 0.1f;           // Posters - reduz bastante a área de colisão
constexpr float SHRINK_BARRIERS = 0.8f;          // Barreiras e armcos
constexpr float SHRINK_LARGE_OBJECTS = 0.4f;     // Cercas, muros, objetos grandes
constexpr float SHRINK_SOLID_WALLS = 1.0f;       // Paredes sólidas (colisão no limite)
constexpr float SHRINK_DEFAULT = 1.0f;           // Sem redução

// Tamanhos de célula para spatial hashing
constexpr float CELL_SIZE_SMALL = 2.0f;          // Para objetos pequenos
constexpr float CELL_SIZE_DEFAULT = 5.0f;        // Tamanho padrão

// Tolerâncias numéricas
constexpr float EPSILON = 1e-6f;                 // Tolerância para comparações de ponto flutuante

// ============================================================================
// FUNÇÕES AUXILIARES
// ============================================================================

/**
 * Verifica se um ponto está dentro de uma zona de exclusão
 * @param x Coordenada X do ponto
 * @param z Coordenada Z do ponto
 * @return true se o ponto está em uma zona de exclusão
 */
bool isInExclusionZone(float x, float z) {
    for (const auto& zone : exclusionZones) {
        if (x >= zone.minX && x <= zone.maxX && z >= zone.minZ && z <= zone.maxZ) {
            return true;
        }
    }
    return false;
}

/**
 * Verifica se um ponto está dentro de um triângulo no plano XZ usando coordenadas baricêntricas
 * @param p Ponto a verificar
 * @param a Primeiro vértice do triângulo
 * @param b Segundo vértice do triângulo
 * @param c Terceiro vértice do triângulo
 * @param outU Coordenada baricêntrica U (output)
 * @param outV Coordenada baricêntrica V (output)
 * @param outW Coordenada baricêntrica W (output)
 * @return true se o ponto está dentro do triângulo
 */
bool pointInTriangleXZ(const glm::vec2& p, const glm::vec2& a, const glm::vec2& b, const glm::vec2& c,
                       float& outU, float& outV, float& outW) {
    float denom = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    if (std::abs(denom) < EPSILON) {
        return false; // Triângulo degenerado
    }
    outU = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / denom;
    outV = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / denom;
    outW = 1.0f - outU - outV;
    return outU >= 0.0f && outV >= 0.0f && outW >= 0.0f;
}

/**
 * Converte uma string para minúsculas de forma segura
 * @param str String a converter
 * @return String em minúsculas
 */
std::string toLower(const std::string& str) {
    std::string lower = str;
    for (char& c : lower) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return lower;
}

/**
 * Verifica se um material representa um obstáculo colidível
 * @param materialName Nome do material a verificar
 * @return true se o material é um obstáculo
 */
bool isObstacleMaterial(const std::string& materialName) {
    if (materialName.empty()) {
        return false;
    }
    
    std::string lower = toLower(materialName);
    
    // Exceções - materiais que NÃO são obstáculos mesmo contendo keywords
    // Estes são materiais da pista que não devem bloquear o carro
    if (lower == "material" || lower.find("material_") == 0 || lower == "racetrack") {
        return false;
    }
    
    // Lista de keywords que identificam obstáculos
    // Organizadas por categoria para melhor manutenibilidade
    const char* obstacleKeywords[] = {
        // Barreiras e proteções
        "barrier",      // Cobre todas as barreiras (red_metal_barrier, white_metal_barrier, etc.)
        "armco",        // Cobre armco_orange, black_armco, blue_armco, etc.
        "armc",         // Cobre darkgrey_armc, grey_armc (sem "o" no final)
        "parachoque",   // Barreiras amarelas dentro da pista
        "mat_0",        // Material que usa textura 0.png (barreira amarela)
        "model_97",     // Material relacionado a barreiras
        
        // Estruturas verticais
        "pillar",       // Pilares
        "pole",         // Postes
        "post",         // Postes
        "lamp",         // Lâmpadas/postes de luz
        
        // Cercas e muros
        "fence",        // Cercas
        "wall",         // Muros
        "wire",         // Arame/grade
        
        // Veículos e objetos grandes
        "trailer",      // Trailers
        "truck",        // Caminhões
        "block",        // Blocos
        
        // Outros obstáculos
        "cone",         // Cones de trânsito
        "backside",     // Parte traseira de objetos
        "tyre",         // Pneus
        "tire",         // Pneus (inglês US)
        "wheel"         // Rodas
    };
    
    // Verifica se o material contém alguma das keywords
    for (const char* keyword : obstacleKeywords) {
        if (lower.find(keyword) != std::string::npos) {
            return true;
        }
    }
    
    return false;
}

/**
 * Verifica se um material representa asfalto/pista
 * @param materialName Nome do material a verificar
 * @return true se o material é pista/asfalto
 */
bool isTrackSurfaceMaterial(const std::string& materialName) {
    if (materialName.empty()) {
        return false;
    }
    std::string lower = toLower(materialName);
    return lower == "racetrack" ||
           lower.find("road_marking") != std::string::npos ||
           lower.find("bitumen") != std::string::npos ||
           lower.find("conc") != std::string::npos ||
           lower.find("kerb") != std::string::npos ||
           lower.find("skids") != std::string::npos;
}

/**
 * Verifica se um material representa pneus/rodas (obstáculos baixos mas sólidos)
 * @param materialName Nome do material a verificar
 * @return true se o material é de pneus/rodas
 */
bool isTyreMaterial(const std::string& materialName) {
    if (materialName.empty()) {
        return false;
    }
    std::string lower = toLower(materialName);
    return lower.find("tyre") != std::string::npos ||
           lower.find("tire") != std::string::npos ||
           lower.find("wheel") != std::string::npos;
}

/**
 * Verifica se um material representa terreno (pista ou relva)
 * @param materialName Nome do material a verificar
 * @return true se o material é terreno
 */
bool isGroundMaterial(const std::string& materialName) {
    if (materialName.empty()) {
        return false;
    }
    
    std::string lower = toLower(materialName);
    
    bool isTrack = (lower == "racetrack" || 
                    lower.find("material") == 0 || 
                    lower == "material" ||
                    lower.find("road_marking") != std::string::npos ||
                    lower.find("kerb") != std::string::npos ||
                    lower.find("conc") != std::string::npos ||
                    lower.find("bitumen") != std::string::npos ||
                    lower.find("skids") != std::string::npos);
    
    bool isGrass = (lower.find("grass") != std::string::npos || 
                    lower == "green" || 
                    lower.find("grass_terrain") != std::string::npos ||
                    lower.find("supergrass") != std::string::npos ||
                    lower.find("terrain") != std::string::npos);
    
    return isTrack || isGrass;
}

/**
 * Determina o fator de redução (shrink) para um obstáculo baseado no seu material
 * O shrink reduz o tamanho da bounding box para evitar falsos positivos
 * @param materialName Nome do material do obstáculo
 * @return Fator de redução (0.0 a 1.0, onde 1.0 = sem redução)
 */
float obstacleShrinkFactor(const std::string& materialName) {
    if (materialName.empty()) {
        return SHRINK_DEFAULT;
    }
    
    std::string lower = toLower(materialName);

    if (lower.find("poster") != std::string::npos) {
        return SHRINK_POSTER;
    }

    if (isTyreMaterial(lower)) {
        return SHRINK_BARRIERS;
    }

    if (lower == "grey_armc" || lower == "darkgrey_armc") {
        return SHRINK_SOLID_WALLS;
    }
    
    // Objetos pequenos (postes, pilares, lâmpadas) - shrink maior para evitar falsos positivos
    if (lower.find("pillar") != std::string::npos ||
        lower.find("post") != std::string::npos ||
        lower.find("pole") != std::string::npos ||
        lower.find("lamp") != std::string::npos ||
        lower.find("tyre") != std::string::npos ||
        lower.find("tire") != std::string::npos ||
        lower.find("wheel") != std::string::npos) {
        return SHRINK_SMALL_OBJECTS;
    }
    
    // Barreiras e armcos - shrink menor para garantir colisão completa
    // Importante: barreiras devem bloquear completamente o caminho
    if (lower.find("barrier") != std::string::npos ||
        lower.find("armco") != std::string::npos ||
        lower.find("armc") != std::string::npos ||
        lower.find("parachoque") != std::string::npos ||
        lower == "mat_0" ||
        lower.find("model_97") != std::string::npos) {
        return SHRINK_BARRIERS;
    }
    
    // Objetos grandes (cercas, muros) - shrink médio
    return SHRINK_LARGE_OBJECTS;
}

/**
 * Determina o tamanho da célula para spatial hashing baseado no material
 * Células menores são usadas para objetos pequenos para melhor precisão
 * @param materialName Nome do material do obstáculo
 * @return Tamanho da célula para spatial hashing
 */
float obstacleCellSize(const std::string& materialName) {
    if (materialName.empty()) {
        return CELL_SIZE_DEFAULT;
    }
    
    std::string lower = toLower(materialName);
    
    // Objetos pequenos (postes, pilares, lâmpadas) - células menores para melhor precisão
    if (lower.find("pillar") != std::string::npos ||
        lower.find("post") != std::string::npos ||
        lower.find("pole") != std::string::npos ||
        lower.find("lamp") != std::string::npos ||
        lower.find("tyre") != std::string::npos ||
        lower.find("tire") != std::string::npos ||
        lower.find("wheel") != std::string::npos) {
        return CELL_SIZE_SMALL;
    }
    
    // Cercas também se beneficiam de células menores
    if (lower.find("fence") != std::string::npos) {
        return CELL_SIZE_SMALL;
    }
    
    return CELL_SIZE_DEFAULT;
}

// ============================================================================
// ESTRUTURAS PARA SPATIAL HASHING
// ============================================================================

/**
 * Estrutura para armazenar os limites de uma célula no spatial hash
 */
struct CellBounds {
    glm::vec3 min;
    glm::vec3 max;
};

/**
 * Gera uma chave única para uma célula no spatial hash
 * @param x Coordenada X da célula
 * @param z Coordenada Z da célula
 * @return Chave única para a célula
 */
long long cellKey(int x, int z) {
    return (static_cast<long long>(x) << 32) ^ static_cast<unsigned int>(z);
}

// ============================================================================
// FUNÇÕES DE COLISÃO CIRCLE-AABB (plano XZ)
// ============================================================================

/**
 * Verifica se um círculo (no plano XZ) intersecta com um AABB
 * @param center Centro do círculo
 * @param radius Raio do círculo
 * @param min Canto mínimo do AABB
 * @param max Canto máximo do AABB
 * @return true se há interseção
 */
bool circleIntersectsAabbXZ(const glm::vec3& center, float radius, const glm::vec3& min, const glm::vec3& max) {
    // Encontra o ponto mais próximo do círculo dentro do AABB
    float clampedX = glm::clamp(center.x, min.x, max.x);
    float clampedZ = glm::clamp(center.z, min.z, max.z);
    
    // Calcula a distância ao quadrado do centro ao ponto mais próximo
    float dx = center.x - clampedX;
    float dz = center.z - clampedZ;
    float distSq = dx * dx + dz * dz;
    
    // Se a distância ao quadrado é menor que o raio ao quadrado, há interseção
    return distSq < (radius * radius);
}

/**
 * Empurra um círculo para fora de um AABB no plano XZ
 * Esta função resolve a colisão movendo o círculo para a posição mais próxima fora do AABB
 * @param center Centro do círculo (modificado in-place)
 * @param radius Raio do círculo
 * @param min Canto mínimo do AABB
 * @param max Canto máximo do AABB
 */
void pushOutCircleFromAabbXZ(glm::vec3& center, float radius, const glm::vec3& min, const glm::vec3& max) {
    // Encontra o ponto mais próximo do círculo dentro do AABB
    float clampedX = glm::clamp(center.x, min.x, max.x);
    float clampedZ = glm::clamp(center.z, min.z, max.z);
    float dx = center.x - clampedX;
    float dz = center.z - clampedZ;
    float distSq = dx * dx + dz * dz;

    // Se o círculo está fora do AABB, não precisa fazer nada
    if (distSq > EPSILON) {
        float dist = std::sqrt(distSq);
        float push = radius - dist;
        if (push > 0.0f) {
            // Empurra o círculo na direção oposta ao ponto mais próximo
            center.x += (dx / dist) * push;
            center.z += (dz / dist) * push;
        }
        return;
    }

    // Caso especial: círculo está completamente dentro do AABB
    // Empurra para o lado mais próximo
    float left = center.x - min.x;
    float right = max.x - center.x;
    float down = center.z - min.z;
    float up = max.z - center.z;
    float minSide = std::min(std::min(left, right), std::min(down, up));
    
    if (minSide == left) {
        center.x = min.x - radius;
    } else if (minSide == right) {
        center.x = max.x + radius;
    } else if (minSide == down) {
        center.z = min.z - radius;
    } else {
        center.z = max.z + radius;
    }
}

/**
 * Verifica se um material representa uma barreira
 * @param materialName Nome do material (já em minúsculas)
 * @return true se é uma barreira
 */
bool isBarrierMaterial(const std::string& materialName) {
    return materialName.find("barrier") != std::string::npos ||
           materialName.find("armco") != std::string::npos ||
           materialName.find("armc") != std::string::npos ||
           materialName.find("parachoque") != std::string::npos ||
           materialName.find("tyre") != std::string::npos ||
           materialName.find("tire") != std::string::npos ||
           materialName.find("wheel") != std::string::npos ||
           materialName == "mat_0" ||
           materialName.find("model_97") != std::string::npos;
}
}

// ============================================================================
// CONSTRUTOR E INICIALIZAÇÃO
// ============================================================================

/**
 * Construtor da Track
 * Carrega o modelo OBJ e inicializa o sistema de colisões
 * @param modelPath Caminho para o ficheiro OBJ do modelo da pista
 */
Track::Track(const std::string& modelPath)
    : position(0.0f), scale(1.0f), rotation(0.0f),
      boundsMin(0.0f), boundsMax(0.0f), avgY(0.0f),
      finishLineZ(6.461f) {  // Linha de meta alinhada com a faixa desenhada
    
    // Carrega o modelo OBJ
    ObjLoader::loadOBJ(modelPath, meshes);

    // ========================================================================
    // Calcula os bounds (limites) do modelo e altura média
    // ========================================================================
    
    bool hasVertex = false;
    glm::vec3 minB(1e9f), maxB(-1e9f);
    double sumY = 0.0;
    size_t count = 0;
    
    for (const auto& mesh : meshes) {
        for (const auto& v : mesh.vertices) {
            hasVertex = true;
            minB = glm::min(minB, v.position);
            maxB = glm::max(maxB, v.position);
            sumY += v.position.y;
            ++count;
        }
    }
    
    if (hasVertex) {
        boundsMin = minB;
        boundsMax = maxB;
        if (count > 0) {
            avgY = static_cast<float>(sumY / static_cast<double>(count));
        }
    }

    // ========================================================================
    // Constrói o sistema de colisões usando spatial hashing
    // ========================================================================
    
    for (const auto& mesh : meshes) {
        // Ignora meshes que não são obstáculos
        if (!isObstacleMaterial(mesh.materialName)) {
            continue;
        }
        
        // Ignora meshes vazios
        if (mesh.vertices.empty()) {
            continue;
        }
        
        // Determina o tamanho da célula para este tipo de obstáculo
        const float cellSize = obstacleCellSize(mesh.materialName);
        
        // Spatial hashing: agrupa vértices em células para otimização
        std::unordered_map<long long, CellBounds> cells;
        cells.reserve(mesh.vertices.size() / 4); // Reserva espaço estimado
        
        // Agrupa vértices em células
        for (const auto& v : mesh.vertices) {
            int ix = static_cast<int>(std::floor(v.position.x / cellSize));
            int iz = static_cast<int>(std::floor(v.position.z / cellSize));
            long long key = cellKey(ix, iz);
            
            auto it = cells.find(key);
            if (it == cells.end()) {
                // Nova célula - inicializa com este vértice
                cells.emplace(key, CellBounds{v.position, v.position});
            } else {
                // Célula existente - expande os bounds
                it->second.min = glm::min(it->second.min, v.position);
                it->second.max = glm::max(it->second.max, v.position);
            }
        }
        
        // Cria bounding boxes para cada célula
        float shrink = obstacleShrinkFactor(mesh.materialName);
        for (const auto& entry : cells) {
            obstacleBoxes.push_back({
                entry.second.min,
                entry.second.max,
                shrink,
                mesh.materialName
            });
        }
    }
}

Track::~Track() {
}

/**
 * Obtém a altura do terreno em um ponto específico (X, Z)
 * Usa interpolação baricêntrica sobre os triângulos do modelo
 * @param x Coordenada X do ponto
 * @param z Coordenada Z do ponto
 * @param outY Altura calculada (output)
 * @return true se uma altura foi encontrada
 */
bool Track::getHeightAt(float x, float z, float& outY) const {
    glm::mat4 model = getModelMatrix();
    float bestY = -std::numeric_limits<float>::infinity();
    bool found = false;
    glm::vec2 p(x, z);

    // Itera sobre todos os meshes e triângulos
    for (const auto& mesh : meshes) {
        if (mesh.indices.size() < 3) {
            continue; // Precisa de pelo menos 3 índices para formar um triângulo
        }
        
        // Processa triângulos (3 índices por triângulo)
        for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            const Vertex& v0 = mesh.vertices[mesh.indices[i]];
            const Vertex& v1 = mesh.vertices[mesh.indices[i + 1]];
            const Vertex& v2 = mesh.vertices[mesh.indices[i + 2]];

            // Transforma vértices para coordenadas do mundo
            glm::vec3 p0 = glm::vec3(model * glm::vec4(v0.position, 1.0f));
            glm::vec3 p1 = glm::vec3(model * glm::vec4(v1.position, 1.0f));
            glm::vec3 p2 = glm::vec3(model * glm::vec4(v2.position, 1.0f));

            // Verifica se o ponto está dentro do triângulo no plano XZ
            float u = 0.0f, v = 0.0f, w = 0.0f;
            if (!pointInTriangleXZ(p, glm::vec2(p0.x, p0.z), glm::vec2(p1.x, p1.z), 
                                  glm::vec2(p2.x, p2.z), u, v, w)) {
                continue; // Ponto não está neste triângulo
            }

            // Interpola a altura usando coordenadas baricêntricas
            float y = u * p0.y + v * p1.y + w * p2.y;
            
            // Mantém a altura mais alta (para lidar com sobreposições)
            if (y > bestY) {
                bestY = y;
                found = true;
            }
        }
    }

    if (found) {
        outY = bestY;
    }
    return found;
}

/**
 * Obtém a altura do terreno (pista/relva) em um ponto específico (X, Z)
 * Ignora obstáculos e objetos elevados para evitar "voo" do carro
 * @param x Coordenada X do ponto
 * @param z Coordenada Z do ponto
 * @param outY Altura calculada (output)
 * @return true se uma altura foi encontrada
 */
bool Track::getGroundHeightAt(float x, float z, float& outY) const {
    glm::mat4 model = getModelMatrix();
    float bestY = -std::numeric_limits<float>::infinity();
    bool found = false;
    glm::vec2 p(x, z);

    for (const auto& mesh : meshes) {
        if (!isGroundMaterial(mesh.materialName)) {
            continue;
        }
        if (mesh.indices.size() < 3) {
            continue;
        }
        
        for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            const Vertex& v0 = mesh.vertices[mesh.indices[i]];
            const Vertex& v1 = mesh.vertices[mesh.indices[i + 1]];
            const Vertex& v2 = mesh.vertices[mesh.indices[i + 2]];

            glm::vec3 p0 = glm::vec3(model * glm::vec4(v0.position, 1.0f));
            glm::vec3 p1 = glm::vec3(model * glm::vec4(v1.position, 1.0f));
            glm::vec3 p2 = glm::vec3(model * glm::vec4(v2.position, 1.0f));

            float u = 0.0f, v = 0.0f, w = 0.0f;
            if (!pointInTriangleXZ(p, glm::vec2(p0.x, p0.z), glm::vec2(p1.x, p1.z), 
                                  glm::vec2(p2.x, p2.z), u, v, w)) {
                continue;
            }

            float y = u * p0.y + v * p1.y + w * p2.y;
            if (y > bestY) {
                bestY = y;
                found = true;
            }
        }
    }

    if (found) {
        outY = bestY;
    }
    return found;
}

/**
 * Obtém o material da pista em um ponto específico (X, Z)
 * Similar a getHeightAt, mas retorna o material do triângulo mais alto
 * @param x Coordenada X do ponto
 * @param z Coordenada Z do ponto
 * @param outMaterial Nome do material encontrado (output)
 * @return true se um material foi encontrado
 */
bool Track::getMaterialAt(float x, float z, std::string& outMaterial) const {
    glm::mat4 model = getModelMatrix();
    float bestY = -std::numeric_limits<float>::infinity();
    bool found = false;
    glm::vec2 p(x, z);

    // Itera sobre todos os meshes e triângulos
    for (const auto& mesh : meshes) {
        if (mesh.indices.size() < 3) {
            continue;
        }
        
        for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            const Vertex& v0 = mesh.vertices[mesh.indices[i]];
            const Vertex& v1 = mesh.vertices[mesh.indices[i + 1]];
            const Vertex& v2 = mesh.vertices[mesh.indices[i + 2]];

            // Transforma vértices para coordenadas do mundo
            glm::vec3 p0 = glm::vec3(model * glm::vec4(v0.position, 1.0f));
            glm::vec3 p1 = glm::vec3(model * glm::vec4(v1.position, 1.0f));
            glm::vec3 p2 = glm::vec3(model * glm::vec4(v2.position, 1.0f));

            // Verifica se o ponto está dentro do triângulo no plano XZ
            float u = 0.0f, v = 0.0f, w = 0.0f;
            if (!pointInTriangleXZ(p, glm::vec2(p0.x, p0.z), glm::vec2(p1.x, p1.z), 
                                  glm::vec2(p2.x, p2.z), u, v, w)) {
                continue;
            }

            // Interpola a altura
            float y = u * p0.y + v * p1.y + w * p2.y;
            
            // Mantém o material do triângulo mais alto
            if (y > bestY) {
                bestY = y;
                outMaterial = mesh.materialName;
                found = true;
            }
        }
    }

    return found;
}

float Track::getFinishLineZWorld() const {
    return position.z + finishLineZ * scale.z;
}

/**
 * Resolve colisões entre o carro e a pista/obstáculos
 * Esta função verifica:
 * 1. Limites da pista (bounds)
 * 2. Colisões com obstáculos (barreiras, postes, etc.)
 * 
 * @param positionInOut Posição do carro (modificada se houver colisão)
 * @param radius Raio de colisão do carro
 * @param outMaterial Material do obstáculo colidido (opcional, para debug)
 * @return true se houve colisão
 */
bool Track::resolveCollisions(glm::vec3& positionInOut, float radius, std::string* outMaterial) const {
    bool collided = false;
    if (outMaterial) {
        outMaterial->clear();
    }

    // ========================================================================
    // FASE 1: Verificação de limites da pista
    // ========================================================================
    
    // Calcula os limites do mundo da pista
    glm::vec3 worldMin = position + boundsMin * scale;
    glm::vec3 worldMax = position + boundsMax * scale;
    
    // Adiciona um inset baseado no raio para evitar que o carro toque nas bordas
    float inset = radius * 2.0f;
    worldMin.x += inset;
    worldMin.z += inset;
    worldMax.x -= inset;
    worldMax.z -= inset;

    // Verifica e corrige colisões com os limites X
    if (positionInOut.x - radius < worldMin.x) {
        positionInOut.x = worldMin.x + radius;
        collided = true;
        if (outMaterial) {
            *outMaterial = "track_bounds";
        }
    } else if (positionInOut.x + radius > worldMax.x) {
        positionInOut.x = worldMax.x - radius;
        collided = true;
        if (outMaterial) {
            *outMaterial = "track_bounds";
        }
    }

    // Verifica e corrige colisões com os limites Z
    if (positionInOut.z - radius < worldMin.z) {
        positionInOut.z = worldMin.z + radius;
        collided = true;
        if (outMaterial) {
            *outMaterial = "track_bounds";
        }
    } else if (positionInOut.z + radius > worldMax.z) {
        positionInOut.z = worldMax.z - radius;
        collided = true;
        if (outMaterial) {
            *outMaterial = "track_bounds";
        }
    }

    // ========================================================================
    // FASE 2: Verificação de colisões com obstáculos
    // ========================================================================
    
    if (obstacleBoxes.empty()) {
        return collided;
    }

    // Informações do carro para verificação de altura
    float carY = positionInOut.y;
    float carBaseY = carY - CAR_BASE_OFFSET;  // Base do carro (rodas)
    float carTopY = carY + CAR_HEIGHT;        // Topo do carro

    // Itera sobre todos os obstáculos
    for (const auto& localBox : obstacleBoxes) {
        // Converte coordenadas locais para coordenadas do mundo
        glm::vec3 worldMinBox = position + localBox.min * scale;
        glm::vec3 worldMaxBox = position + localBox.max * scale;
        
        // Aplica shrink se necessário (reduz o tamanho da bounding box)
        if (localBox.shrink < 1.0f) {
            glm::vec3 center = (worldMinBox + worldMaxBox) * 0.5f;
            worldMinBox = center + (worldMinBox - center) * localBox.shrink;
            worldMaxBox = center + (worldMaxBox - center) * localBox.shrink;
        }
        
        // Verifica se o centro do objeto está em zona de exclusão
        float boxCenterX = (worldMinBox.x + worldMaxBox.x) * 0.5f;
        float boxCenterZ = (worldMinBox.z + worldMaxBox.z) * 0.5f;
        if (isInExclusionZone(boxCenterX, boxCenterZ)) {
            continue; // Objeto está em zona de exclusão, ignora
        }
        
        // ====================================================================
        // Verificação de altura - evita colisões com objetos muito acima/abaixo
        // ====================================================================
        
        float boxMinY = worldMinBox.y;
        float boxMaxY = worldMaxBox.y;
        
        // Determina se é uma barreira (barreiras têm regras mais rigorosas)
        std::string lowerBoxName = toLower(localBox.materialName);
        bool isBarrier = isBarrierMaterial(lowerBoxName);
        
        if (isBarrier) {
            // Barreiras: verificação mais rigorosa - não permite passar por cima
            // Só ignora se estiver muito acima do topo do carro ou muito abaixo das rodas
            if (boxMinY > carTopY + BARRIER_HEIGHT_TOLERANCE) {
                continue; // Barreira muito acima, ignora
            }
            if (boxMaxY < carBaseY - BARRIER_HEIGHT_TOLERANCE) {
                continue; // Barreira muito abaixo, ignora
            }
        } else {
            // Outros objetos: verificação mais permissiva
            // Ignora objetos muito altos (ex: postes, sinais elevados)
            if (boxMinY > carY + CAR_HEIGHT + HEIGHT_TOLERANCE) {
                continue; // Objeto muito alto, ignora
            }
            // Ignora objetos muito baixos (ex: objetos enterrados)
            if (boxMaxY < carY - HEIGHT_TOLERANCE) {
                continue; // Objeto muito baixo, ignora
            }
        }
        
        // ====================================================================
        // Verificação de interseção no plano XZ
        // ====================================================================
        
        if (!circleIntersectsAabbXZ(positionInOut, radius, worldMinBox, worldMaxBox)) {
            continue; // Não há interseção, passa para o próximo obstáculo
        }
        
        // ====================================================================
        // Resolve a colisão empurrando o carro para fora
        // ====================================================================
        
        pushOutCircleFromAabbXZ(positionInOut, radius, worldMinBox, worldMaxBox);
        collided = true;
        
        if (outMaterial) {
            *outMaterial = localBox.materialName;
        }
        
        // Nota: Não retornamos imediatamente aqui para permitir múltiplas colisões
        // serem resolvidas em um único frame, mas na prática geralmente só há uma
    }

    return collided;
}

void Track::draw(unsigned int shaderID) const {
    for (const auto& mesh : meshes) {
        mesh.draw(shaderID);
    }
}

glm::mat4 Track::getModelMatrix() const {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, scale);
    return model;
}

/**
 * Verifica se o carro cruzou a linha de meta
 * Detecta quando o carro cruza a linha no sentido correto (de trás para frente)
 * @param currentPos Posição atual do carro
 * @param previousPos Posição anterior do carro
 * @return true se o carro cruzou a linha de meta no sentido correto
 */
bool Track::checkFinishLineCrossing(const glm::vec3& currentPos, const glm::vec3& previousPos) const {
    // Calcula a posição da linha de meta no mundo
    float worldFinishLineZ = getFinishLineZWorld();
    float threshold = 1.1f; // Meia largura da zona de detecção (ligeira margem)
    constexpr float kFinishMinX = -14.3434f - 3.0f;
    constexpr float kFinishMaxX = -14.3434f + 3.0f;
    bool inXRange = currentPos.x >= kFinishMinX && currentPos.x <= kFinishMaxX;
    
    // Só conta se estiver na faixa de asfalto
    bool onTrack = true;
    std::string material;
    if (getMaterialAt(currentPos.x, currentPos.z, material)) {
        onTrack = isTrackSurfaceMaterial(material);
    }
    
    // Só conta como cruzamento se veio na direção correta e dentro da faixa
    bool isInside = std::abs(currentPos.z - worldFinishLineZ) <= threshold;
    bool wasInside = std::abs(previousPos.z - worldFinishLineZ) <= threshold;

    return isInside && !wasInside && inXRange && onTrack;
}
