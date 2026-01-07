#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "../common/shader.hpp"
#include "../common/camera.hpp"
#include "../common/track.hpp"
#include "../common/car.hpp"
#include "../common/gamestate.hpp"
#include "../common/hud.hpp"
#include "../common/menu.hpp"
#include "../common/records.hpp"
#include "../common/audio.hpp"

// Window dimensions
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;

// Global objects
Camera* g_camera = nullptr;
Track* g_track = nullptr;
Car* g_car = nullptr;
GameState* g_gameState = nullptr;
RecordsManager* g_recordsManager = nullptr;
Shader* g_carShader = nullptr;
Shader* g_trackShader = nullptr;
Shader* g_sparkShader = nullptr;
Shader* g_smokeShader = nullptr;
HUD* g_hud = nullptr;
Menu* g_menu = nullptr;
AudioManager* g_audioManager = nullptr;
GLFWwindow* g_window = nullptr;
bool g_cullEnabled = true;
bool g_collisionDebug = false;
bool g_gamePaused = false; // Estado de pause do jogo (deprecated - usar g_menuState)
MenuState g_menuState = MenuState::MENU_PRINCIPAL; // Estado atual do menu/jogo
std::string g_lastCollisionMaterial;
glm::vec3 g_carPreviousPosition(0.0f); // Para detecção de linha de meta

int g_gear = 1;

// ========================================================================
// SISTEMA DE MÚLTIPLAS CÂMERAS
// ========================================================================

enum class CameraMode {
    THIRD_PERSON,  // Vista de terceira pessoa (padrão)
    FIRST_PERSON,  // Vista de primeira pessoa (dentro do carro)
    CHASE,         // Vista perseguidora (mais próxima)
    FREE           // Câmera livre (controlada pelo rato)
};

CameraMode g_cameraMode = CameraMode::THIRD_PERSON;
glm::vec3 g_freeCamPos(0.0f, 50.0f, 50.0f);
glm::vec3 g_freeCamFront(0.0f, 0.0f, -1.0f);
float g_freeCamYaw = -90.0f;
float g_freeCamPitch = 0.0f;
double g_lastMouseX = 0.0;
double g_lastMouseY = 0.0;
bool g_firstMouse = true;
bool g_freeCamDragging = false;
constexpr float kFreeCamSensitivity = 0.1f;
constexpr float kFreeCamPanSpeed = 0.03f;
constexpr float kFreeCamZoomSpeed = 1.5f;
const int kMaxGear = 5;
const float kGearFactors[kMaxGear] = {0.4f, 0.55f, 0.7f, 0.85f, 1.0f};
const float kBaseMaxSpeed = 25.0f; // Reduzido de 40.0f para melhor controle
const float kBaseAcceleration = 4.0f;
float g_hudUpdateTimer = 0.0f; // Timer para atualizar HUD no terminal
const float kHudUpdateInterval = 4.0f; // Atualizar HUD a cada 4 segundos

// Diagnostic quad
unsigned int debugVAO = 0, debugVBO = 0;
Shader* debugShader = nullptr;

namespace {
constexpr float kFinishLineCenterX = -14.3434f;
constexpr float kFinishLineCenterZ = 6.461f;
constexpr float kFinishLineWidthX = 6.0f;
constexpr float kFinishLineDepthZ = 2.0f;
constexpr float kFinishLineSquare = 1.0f;
constexpr float kFinishLineYOffset = 0.02f;

void drawFinishLineChecker() {
    if (!debugShader || debugVAO == 0 || !g_track || !g_camera) {
        return;
    }

    const int cols = static_cast<int>(kFinishLineWidthX / kFinishLineSquare);
    const int rows = static_cast<int>(kFinishLineDepthZ / kFinishLineSquare);
    const float startX = kFinishLineCenterX - kFinishLineWidthX * 0.5f + kFinishLineSquare * 0.5f;
    const float startZ = kFinishLineCenterZ - kFinishLineDepthZ * 0.5f + kFinishLineSquare * 0.5f;

    GLboolean cullEnabled;
    glGetBooleanv(GL_CULL_FACE, &cullEnabled);
    glDisable(GL_CULL_FACE);

    debugShader->use();
    debugShader->setMat4("view", g_camera->getViewMatrix());
    debugShader->setMat4("projection", g_camera->getProjectionMatrix(WINDOW_WIDTH, WINDOW_HEIGHT));

    glBindVertexArray(debugVAO);
    for (int j = 0; j < rows; ++j) {
        for (int i = 0; i < cols; ++i) {
            float x = startX + i * kFinishLineSquare;
            float z = startZ + j * kFinishLineSquare;
            float y = 0.0f;
            if (g_track->getGroundHeightAt(x, z, y)) {
                y += kFinishLineYOffset;
            } else {
                y = g_track->getAvgY() + kFinishLineYOffset;
            }

            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(x, y, z));
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            model = glm::scale(model, glm::vec3(kFinishLineSquare * 0.5f, kFinishLineSquare * 0.5f, 1.0f));
            debugShader->setMat4("model", model);

            bool white = ((i + j) % 2) == 0;
            debugShader->setVec3("color", white ? glm::vec3(1.0f) : glm::vec3(0.0f));
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
    }
    glBindVertexArray(0);

    if (cullEnabled) {
        glEnable(GL_CULL_FACE);
    }
}

bool isInFinishLineZone(const glm::vec3& pos) {
    const float halfWidthX = kFinishLineWidthX * 0.5f;
    const float halfDepthZ = kFinishLineDepthZ * 0.5f;
    return pos.x >= (kFinishLineCenterX - halfWidthX) &&
           pos.x <= (kFinishLineCenterX + halfWidthX) &&
           std::abs(pos.z - kFinishLineCenterZ) <= halfDepthZ;
}
} // namespace

struct Spark {
    glm::vec3 pos;
    glm::vec3 vel;
    float life;
};

struct SparkVertex {
    glm::vec3 pos;
    float life;
};

// ============================================================================
// SISTEMA DE FUMO DO ESCAPE
// ============================================================================

struct Smoke {
    glm::vec3 pos;
    glm::vec3 vel;
    float life;
    float size; // Tamanho da partícula (cresce com o tempo)
};

struct SmokeVertex {
    glm::vec3 pos;
    float life;
    float size;
};

const int kMaxSparks = 200; // Otimizado para melhor performance
const int kMaxSmoke = 80; // Partículas de fumo do escape (otimizado)
std::vector<Spark> g_sparks;
std::vector<Smoke> g_smoke;
unsigned int g_sparkVAO = 0, g_sparkVBO = 0;
unsigned int g_smokeVAO = 0, g_smokeVBO = 0;
float g_shakeTime = 0.0f;
float g_shakeStrength = 0.0f;

std::mt19937 g_rng{std::random_device{}()};
std::uniform_real_distribution<float> g_rand01(0.0f, 1.0f);

// ============================================================================
// FUNÇÃO PARA GERAR FUMO DO ESCAPE
// ============================================================================

void spawnSmoke(const glm::vec3& origin, const glm::vec3& carForward, float carSpeed, float carScale) {
    // Só gera fumo se o carro estiver em movimento para a frente
    if (carSpeed < 0.1f) {
        return; // Carro parado ou muito lento
    }
    
    // Limita o número de partículas de fumo
    if (g_smoke.size() >= static_cast<size_t>(kMaxSmoke)) {
        return;
    }
    
    // Intensidade baseada na velocidade (mais fumo quando acelera mais)
    float intensity = glm::clamp(carSpeed / 15.0f, 0.5f, 1.5f);
    
    // Gera partículas de fumo otimizadas (1-2 por frame dependendo da velocidade)
    int particlesToSpawn = static_cast<int>(1.0f + intensity * 1.0f);
    
    for (int i = 0; i < particlesToSpawn; ++i) {
        if (g_smoke.size() >= static_cast<size_t>(kMaxSmoke)) {
            break;
        }
        
    // Posição do escape baseada na escala do carro
    constexpr float kBaseCarScale = 0.001f;
    float scaleFactor = (carScale > 0.0f) ? (carScale / kBaseCarScale) : 1.0f;
    glm::vec3 exhaustPos = origin - carForward * (2.5f * scaleFactor)
        + glm::vec3(0.0f, -0.4f * scaleFactor, 0.0f);
        
        // Adiciona variação aleatória na posição (pequena para manter no escape)
    float offsetX = (g_rand01(g_rng) * 2.0f - 1.0f) * 0.2f * scaleFactor;
    float offsetZ = (g_rand01(g_rng) * 2.0f - 1.0f) * 0.2f * scaleFactor;
        exhaustPos += glm::vec3(offsetX, 0.0f, offsetZ);
        
        // Velocidade do fumo (sai principalmente para trás, com ligeira subida)
        glm::vec3 smokeDir = -carForward * 0.9f + glm::vec3(0.0f, 0.2f, 0.0f);
        smokeDir = glm::normalize(smokeDir);
        
        // Adiciona variação aleatória na direção (mais para trás, menos lateral)
    float speed = (2.0f + g_rand01(g_rng) * 2.5f * intensity) * scaleFactor;
        
        glm::vec3 vel = smokeDir * speed;
        // Menos variação lateral para o fumo sair mais direto do escape
        vel.x += (g_rand01(g_rng) - 0.5f) * 0.2f;
        vel.z += (g_rand01(g_rng) - 0.5f) * 0.2f;
        
        // Vida mais longa que as faíscas (fumo dissipa-se lentamente)
        float life = 2.0f + g_rand01(g_rng) * 3.0f; // 2-5 segundos
        
        // Tamanho inicial maior para melhor visibilidade
    float size = (0.8f + g_rand01(g_rng) * 0.4f) * scaleFactor;
        
        g_smoke.push_back(Smoke{exhaustPos, vel, life, size});
    }
}

// ============================================================================
// FUNÇÕES AUXILIARES PARA DETECÇÃO DE MATERIAIS
// ============================================================================

namespace {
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
     * Verifica se um material representa relva
     * @param materialName Nome do material a verificar
     * @return true se o material é relva
     */
    bool isGrassMaterial(const std::string& materialName) {
        if (materialName.empty()) {
            return false;
        }
        
        std::string lower = toLower(materialName);
        
        // Materiais explícitos de relva
        if (lower.find("grass") != std::string::npos || 
            lower == "green" || 
            lower.find("grass_terrain") != std::string::npos ||
            lower.find("supergrass") != std::string::npos ||
            lower.find("terrain") != std::string::npos) {
            return true;
        }
        
        // Lógica inversa: se NÃO é pista E NÃO é obstáculo conhecido, assume relva
        bool isTrack = (lower == "racetrack" || 
                       lower.find("material") == 0 || 
                       lower == "material" ||
                       lower.find("road_marking") != std::string::npos ||
                       lower.find("kerb") != std::string::npos ||
                       lower.find("conc") != std::string::npos ||
                       lower.find("bitumen") != std::string::npos ||
                       lower.find("skids") != std::string::npos);
        
        bool isObstacle = (lower.find("barrier") != std::string::npos ||
                          lower.find("armco") != std::string::npos ||
                          lower.find("armc") != std::string::npos ||
                          lower.find("fence") != std::string::npos ||
                          lower.find("lamp") != std::string::npos ||
                          lower.find("pole") != std::string::npos ||
                          lower.find("post") != std::string::npos ||
                          lower.find("pillar") != std::string::npos ||
                          lower.find("tyre") != std::string::npos ||
                          lower.find("wheel") != std::string::npos ||
                          lower.find("trailer") != std::string::npos ||
                          lower.find("truck") != std::string::npos ||
                          lower.find("sign") != std::string::npos ||
                          lower.find("cone") != std::string::npos ||
                          lower.find("wire") != std::string::npos ||
                          lower.find("backside") != std::string::npos ||
                          lower.find("trees") != std::string::npos ||
                          lower.find("body") != std::string::npos);
        
        // Se não é pista nem obstáculo, assume que é relva
        return !isTrack && !isObstacle;
    }
    
    // Constantes para detecção de materiais
    constexpr float GRASS_SPEED_MULTIPLIER = 0.7f;  // Reduz velocidade para 70% na relva
    constexpr float MATERIAL_CHECK_INTERVAL = 0.1f; // Verifica material a cada 0.1s
}

/**
 * Cria uma explosão de partículas melhorada na origem especificada
 * Gera múltiplos tipos de partículas para um efeito mais realista:
 * - Faíscas rápidas e brilhantes (explosão inicial)
 * - Partículas médias (fogo/fumo)
 * - Partículas lentas (resíduos)
 * 
 * @param origin Ponto de origem da explosão
 * @param intensity Intensidade da explosão (1.0 = normal, 2.0 = forte)
 */
void spawnSparks(const glm::vec3& origin, float intensity = 1.0f) {
    intensity = glm::clamp(intensity, 0.5f, 3.0f);
    
    // ========================================================================
    // FASE 1: Faíscas rápidas e brilhantes (explosão inicial)
    // ========================================================================
    int fastParticles = static_cast<int>(30 * intensity); // 30-90 partículas rápidas (otimizado)
    for (int i = 0; i < fastParticles; ++i) {
        if (g_sparks.size() >= static_cast<size_t>(kMaxSparks)) {
            break;
        }
        float angle = g_rand01(g_rng) * glm::two_pi<float>();
        float elevation = (g_rand01(g_rng) - 0.5f) * 0.8f; // -0.4 a 0.4
        float speed = 8.0f + g_rand01(g_rng) * 12.0f * intensity; // Velocidade muito alta
        glm::vec3 dir(std::cos(angle) * std::cos(elevation), 
                     std::sin(elevation) + 0.2f, // Ligeiro bias para cima
                     std::sin(angle) * std::cos(elevation));
        dir = glm::normalize(dir);
        float life = 0.3f + g_rand01(g_rng) * 0.4f; // Vida curta para faíscas (0.3-0.7s)
        g_sparks.push_back(Spark{origin, dir * speed, life});
    }
    
    // ========================================================================
    // FASE 2: Partículas médias (fogo/fumo)
    // ========================================================================
    int mediumParticles = static_cast<int>(20 * intensity); // 20-60 partículas médias (otimizado)
    for (int i = 0; i < mediumParticles; ++i) {
        if (g_sparks.size() >= static_cast<size_t>(kMaxSparks)) {
            break;
        }
        float angle = g_rand01(g_rng) * glm::two_pi<float>();
        float elevation = (g_rand01(g_rng) - 0.3f) * 1.2f; // Mais para cima
        float speed = 2.0f + g_rand01(g_rng) * 4.0f * intensity; // Velocidade média
        glm::vec3 dir(std::cos(angle) * std::cos(elevation),
                     std::sin(elevation) + 0.5f, // Bias forte para cima (fumo sobe)
                     std::sin(angle) * std::cos(elevation));
        dir = glm::normalize(dir);
        float life = 0.8f + g_rand01(g_rng) * 1.2f; // Vida mais longa (0.8-2.0s)
        g_sparks.push_back(Spark{origin, dir * speed, life});
    }
    
    // ========================================================================
    // FASE 3: Partículas lentas (resíduos/cinzas)
    // ========================================================================
    int slowParticles = static_cast<int>(15 * intensity); // 15-45 partículas lentas (otimizado)
    for (int i = 0; i < slowParticles; ++i) {
        if (g_sparks.size() >= static_cast<size_t>(kMaxSparks)) {
            break;
        }
        float angle = g_rand01(g_rng) * glm::two_pi<float>();
        float elevation = (g_rand01(g_rng) - 0.5f) * 0.6f;
        float speed = 0.5f + g_rand01(g_rng) * 2.0f; // Velocidade baixa
        glm::vec3 dir(std::cos(angle) * std::cos(elevation),
                     std::sin(elevation),
                     std::sin(angle) * std::cos(elevation));
        dir = glm::normalize(dir);
        float life = 1.5f + g_rand01(g_rng) * 2.0f; // Vida muito longa (1.5-3.5s)
        g_sparks.push_back(Spark{origin, dir * speed, life});
    }
}

// Callback functions
void syncFreeCameraFromCurrent() {
    if (!g_camera) {
        return;
    }
    g_freeCamPos = g_camera->getPosition();
    glm::vec3 dir = g_camera->getTarget() - g_freeCamPos;
    if (glm::length(dir) < 1e-5f) {
        dir = glm::vec3(0.0f, 0.0f, -1.0f);
    }
    dir = glm::normalize(dir);
    g_freeCamFront = dir;
    g_freeCamPitch = glm::degrees(std::asin(glm::clamp(dir.y, -1.0f, 1.0f)));
    g_freeCamYaw = glm::degrees(std::atan2(dir.z, dir.x));
    g_firstMouse = true;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    (void)window;
    glViewport(0, 0, width, height);
    
    // Atualiza dimensões do HUD
    if (g_hud) {
        g_hud->setWindowSize(width, height);
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    (void)window;
    if (g_cameraMode != CameraMode::FREE || !g_camera) {
        g_firstMouse = true;
        return;
    }

    if (!g_freeCamDragging) {
        g_firstMouse = true;
        return;
    }

    if (g_firstMouse) {
        g_lastMouseX = xpos;
        g_lastMouseY = ypos;
        g_firstMouse = false;
        return;
    }

    float xoffset = static_cast<float>(xpos - g_lastMouseX);
    float yoffset = static_cast<float>(g_lastMouseY - ypos);
    g_lastMouseX = xpos;
    g_lastMouseY = ypos;

    xoffset *= kFreeCamSensitivity;
    yoffset *= kFreeCamSensitivity;

    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    glm::vec3 right = glm::normalize(glm::cross(g_freeCamFront, worldUp));
    glm::vec3 up = glm::normalize(glm::cross(right, g_freeCamFront));
    glm::vec3 pan = (-right * xoffset + up * yoffset) * kFreeCamPanSpeed;
    g_freeCamPos += pan;

    g_camera->setPosition(g_freeCamPos);
    g_camera->setTarget(g_freeCamPos + g_freeCamFront);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    (void)window;
    (void)mods;
    if (g_cameraMode != CameraMode::FREE) {
        return;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        g_freeCamDragging = (action == GLFW_PRESS);
        g_firstMouse = true;
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window;
    (void)xoffset;
    if (g_cameraMode != CameraMode::FREE) {
        return;
    }
    g_freeCamPos += g_freeCamFront * static_cast<float>(yoffset) * kFreeCamZoomSpeed;
    g_camera->setPosition(g_freeCamPos);
    g_camera->setTarget(g_freeCamPos + g_freeCamFront);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)scancode;
    (void)mods;

    // ========================================================================
    // PROCESSAMENTO DE INPUT DO MENU (tem prioridade)
    // ========================================================================
    
    if (g_menu && (g_menuState == MenuState::MENU_PRINCIPAL || 
                   g_menuState == MenuState::PAUSE || 
                   g_menuState == MenuState::OPCOES ||
                   g_menuState == MenuState::FINISHED)) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            if (g_menuState == MenuState::MENU_PRINCIPAL || g_menuState == MenuState::FINISHED) {
                glfwSetWindowShouldClose(window, true);
                return;
            }
        }
        MenuState prevState = g_menuState;
        bool handled = g_menu->handleInput(key, action, g_menuState);
        // Se handleInput retornou false, pode ser que o usuário quer sair
        if (!handled && g_menuState == MenuState::MENU_PRINCIPAL && g_menu) {
            int selectedIdx = g_menu->getSelectedIndex();
            // Se "SAIR" está selecionado e o usuário pressionou Enter, Space ou ESC, fecha o jogo
            if (selectedIdx == 2 && action == GLFW_PRESS && 
                (key == GLFW_KEY_ENTER || key == GLFW_KEY_SPACE || key == GLFW_KEY_ESCAPE)) {
                glfwSetWindowShouldClose(window, true);
                return;
            }
        }
        if (handled) {
            // Atualiza g_gamePaused baseado no estado do menu
            g_gamePaused = (g_menuState == MenuState::PAUSE);
            
            // Se saiu do menu principal para jogar, reseta seleção e inicializa o jogo
            // Se saiu do pause, verifica se deve reiniciar
            if (g_menuState == MenuState::JOGANDO) {
                // Verifica se deve reiniciar (foi clicado em REINICIAR no pause)
                if (g_menu && g_menu->shouldResetOnResume()) {
                    // Reinicia o jogo
                    if (g_gameState && g_car) {
                        g_gameState->reset();
                        g_car->stop();
                        float baseY = 0.0f;
                        if (g_track) {
                            float groundY = 0.0f;
                            if (g_track->getGroundHeightAt(-14.7807f, 14.952f, groundY)) {
                                baseY = groundY;
                            } else {
                                baseY = g_track->getAvgY();
                            }
                        }
                        float offsetY = g_car ? g_car->getGroundOffset() : 0.0f;
                        glm::vec3 startPos(-14.7807f, baseY + offsetY, 14.952f);
                        g_car->setPosition(startPos);
                        g_carPreviousPosition = startPos;
                        g_car->setRotation(glm::vec3(0.0f, 180.0f, 0.0f));
                        g_sparks.clear();
                        g_smoke.clear();
                        g_shakeTime = 0.0f;
                        g_shakeStrength = 0.0f;
                        g_gear = 1;
                        float factor = kGearFactors[g_gear - 1];
                        g_car->setMaxSpeed(kBaseMaxSpeed * factor);
                        g_car->setAcceleration(kBaseAcceleration * factor);
                        std::cout << "Jogo reiniciado do menu de pause!" << std::endl;
                    }
                } else {
                    // Apenas reseta seleção (VOLTAR do pause ou INICIAR do menu principal)
                    g_menu->resetSelection();
                    // Se estava no menu principal, inicializa o jogo
                    // (o pause não reinicia automaticamente)
                }
                if (g_audioManager) {
                    if (prevState == MenuState::MENU_PRINCIPAL) {
                        g_audioManager->playIgnitionSound();
                    }
                    g_audioManager->playBackgroundMusic();
                }
            }
            
            return;
        }
    }
    
    // ========================================================================
    // PROCESSAMENTO DE INPUT DO JOGO (quando jogando)
    // ========================================================================
    
    // ESC fecha o jogo se não estiver em menu
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (g_menuState == MenuState::JOGANDO) {
            glfwSetWindowShouldClose(window, true);
        }
        return;
    }
    
    if (key == GLFW_KEY_V && action == GLFW_PRESS) {
        // Alterna entre modos de câmera (funciona mesmo sem carro)
        int currentMode = static_cast<int>(g_cameraMode);
        currentMode = (currentMode + 1) % 4;
        g_cameraMode = static_cast<CameraMode>(currentMode);
        
        const char* modeNames[] = {"Terceira Pessoa", "Primeira Pessoa", "Perseguidora", "Livre"};
        std::cout << "Modo de câmera: " << modeNames[currentMode] << std::endl;
        if (g_cameraMode == CameraMode::FREE) {
            syncFreeCameraFromCurrent();
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
        return;
    }
    
    // Só processa input do jogo se estiver jogando
    if (g_menuState != MenuState::JOGANDO) {
        return;
    }
    
    if (!g_car) {
        return;
    }

    if (key == GLFW_KEY_W) {
        bool pressed = action == GLFW_PRESS || action == GLFW_REPEAT;
        g_car->setAccelerating(pressed);
        if (pressed) {
            g_car->setReversing(false);
            g_car->setBraking(false);
        }
        if (action == GLFW_RELEASE) g_car->setAccelerating(false);
    } else if (key == GLFW_KEY_S) {
        bool pressed = action == GLFW_PRESS || action == GLFW_REPEAT;
        if (pressed) {
            g_car->setAccelerating(false);
        }
        g_car->setBraking(pressed);
        g_car->setReversing(pressed);
        if (action == GLFW_RELEASE) {
            g_car->setBraking(false);
            g_car->setReversing(false);
        }
    } else if (key == GLFW_KEY_SPACE) {
        bool pressed = action == GLFW_PRESS || action == GLFW_REPEAT;
        g_car->setBraking(pressed);
        if (pressed) {
            g_car->setReversing(false);
        }
        if (action == GLFW_RELEASE) g_car->setBraking(false);
    } else if (key == GLFW_KEY_A) {
        g_car->setTurningLeft(action == GLFW_PRESS || action == GLFW_REPEAT);
        if (action == GLFW_RELEASE) g_car->setTurningLeft(false);
    } else if (key == GLFW_KEY_D) {
        g_car->setTurningRight(action == GLFW_PRESS || action == GLFW_REPEAT);
        if (action == GLFW_RELEASE) g_car->setTurningRight(false);
    } else if (key == GLFW_KEY_Q && action == GLFW_PRESS) {
        g_gear = std::max(1, g_gear - 1);
        float factor = kGearFactors[g_gear - 1];
        g_car->setMaxSpeed(kBaseMaxSpeed * factor);
        g_car->setAcceleration(kBaseAcceleration * factor);
        std::cout << "Gear: " << g_gear << std::endl;
    } else if (key == GLFW_KEY_E && action == GLFW_PRESS) {
        g_gear = std::min(kMaxGear, g_gear + 1);
        float factor = kGearFactors[g_gear - 1];
        g_car->setMaxSpeed(kBaseMaxSpeed * factor);
        g_car->setAcceleration(kBaseAcceleration * factor);
        if (g_audioManager) {
            g_audioManager->playGearShiftSound();
        }
        std::cout << "Gear: " << g_gear << std::endl;
    } else if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        // Alterna entre pause e jogando usando o sistema de menu
        if (g_menuState == MenuState::JOGANDO) {
            g_menuState = MenuState::PAUSE;
            g_gamePaused = true;
            if (g_menu) {
                g_menu->resetSelection();
            }
        } else if (g_menuState == MenuState::PAUSE) {
            // Tecla P também volta do pause
            g_menuState = MenuState::JOGANDO;
            g_gamePaused = false;
        }
    } else if (key == GLFW_KEY_M && action == GLFW_PRESS) {
        glm::vec3 pos = g_car->getPosition();
        std::cout << "\n=== INFO DE POSIÇÃO ===" << std::endl;
        std::cout << "Posição atual: (" << pos.x << ", " << pos.y << ", " << pos.z << ")" << std::endl;
        float finishZ = g_track ? g_track->getFinishLineZWorld() : 14.952f;
        std::cout << "Linha de meta em Z = " << finishZ << std::endl;
        std::cout << "Distância até a meta (Z): " << std::abs(pos.z - finishZ) << " unidades" << std::endl;
        if (g_gameState) {
            std::cout << "Volta atual: " << g_gameState->getCurrentLap() << "/" << g_gameState->getMaxLaps() << std::endl;
            std::cout << "Tempo decorrido: " << g_gameState->getElapsedTime() << "s" << std::endl;
        }
        std::cout << "======================\n" << std::endl;
    } else if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        g_cullEnabled = !g_cullEnabled;
        if (g_cullEnabled) {
            glEnable(GL_CULL_FACE);
            std::cout << "Culling: ON" << std::endl;
        } else {
            glDisable(GL_CULL_FACE);
            std::cout << "Culling: OFF" << std::endl;
        }
    } else if (key == GLFW_KEY_F2 && action == GLFW_PRESS) {
        g_collisionDebug = !g_collisionDebug;
        std::cout << "Collision debug: " << (g_collisionDebug ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        // Reset da corrida (funciona tanto no jogo quanto no pause)
        if (g_gameState && g_car) {
            // Se estiver pausado, volta ao jogo após reset
            if (g_menuState == MenuState::PAUSE) {
                g_menuState = MenuState::JOGANDO;
                g_gamePaused = false;
            }
            g_gameState->reset();
            g_car->stop();
            
            // Reposiciona o carro na posição inicial
            float baseY = 0.0f;
            if (g_track) {
                float groundY = 0.0f;
                if (g_track->getGroundHeightAt(-14.7807f, 14.952f, groundY)) {
                    baseY = groundY;
                } else {
                    baseY = g_track->getAvgY();
                }
            }
            float offsetY = g_car ? g_car->getGroundOffset() : 0.0f;
            glm::vec3 startPos(-14.7807f, baseY + offsetY, 14.952f);
            g_car->setPosition(startPos);
            g_carPreviousPosition = startPos;
            g_car->setRotation(glm::vec3(0.0f, 180.0f, 0.0f));
            
            // Limpa efeitos
            g_sparks.clear();
            g_smoke.clear();
            g_shakeTime = 0.0f;
            g_shakeStrength = 0.0f;
            
            // Reset gear
            g_gear = 1;
            float factor = kGearFactors[g_gear - 1];
            g_car->setMaxSpeed(kBaseMaxSpeed * factor);
            g_car->setAcceleration(kBaseAcceleration * factor);
            
            std::cout << "\n=== CORRIDA REINICIADA ===" << std::endl;
            std::cout << "Posição resetada para a linha de partida" << std::endl;
            std::cout << "Gear resetado para 1" << std::endl;
            std::cout << "==========================\n" << std::endl;
        }
    }
}

bool initGLFW() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    g_window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Car Racing 3D", nullptr, nullptr);
    if (!g_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(g_window);
    glfwSetFramebufferSizeCallback(g_window, framebuffer_size_callback);
    glfwSetKeyCallback(g_window, key_callback);
    glfwSetCursorPosCallback(g_window, mouse_callback);
    glfwSetMouseButtonCallback(g_window, mouse_button_callback);
    glfwSetScrollCallback(g_window, scroll_callback);
    glfwSwapInterval(1); // Ativa vsync para suavizar o frame pacing

    return true;
}

bool initGLEW() {
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: " << glewGetErrorString(err) << std::endl;
        return false;
    }

    glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g_cullEnabled = true;
    
    // Debug desabilitado para melhor performance
    // glEnable(GL_DEBUG_OUTPUT);

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    return true;
}

bool initGame() {
    auto start = std::chrono::high_resolution_clock::now();
    
    // Create camera - VERY close to the origin
    g_camera = new Camera(glm::vec3(0.0f, 50.0f, 50.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    g_camera->setFOV(45.0f);

    // Create shaders FIRST before loading models
    g_carShader = new Shader("CarVertexShader.glsl", "CarFragmentShader.glsl");
    g_trackShader = new Shader("TrackVertexShader.glsl", "TrackFragmentShader.glsl");
    g_sparkShader = new Shader("spark.vert", "spark.frag");
    g_smokeShader = new Shader("smoke.vert", "smoke.frag");

    // Create debug shader + quad for diagnostics
    debugShader = new Shader("debug.vert", "debug.frag");
    float quadVertices[] = {
        -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f,
         1.0f,  1.0f, 0.0f,
         1.0f, -1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f
    };
    glGenVertexArrays(1, &debugVAO);
    glGenBuffers(1, &debugVBO);
    glBindVertexArray(debugVAO);
    glBindBuffer(GL_ARRAY_BUFFER, debugVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glGenVertexArrays(1, &g_sparkVAO);
    glGenBuffers(1, &g_sparkVBO);
    glBindVertexArray(g_sparkVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_sparkVBO);
    glBufferData(GL_ARRAY_BUFFER, kMaxSparks * sizeof(SparkVertex), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SparkVertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(SparkVertex), (void*)(sizeof(glm::vec3)));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    // Inicializa VAO/VBO para fumo
    glGenVertexArrays(1, &g_smokeVAO);
    glGenBuffers(1, &g_smokeVBO);
    glBindVertexArray(g_smokeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_smokeVBO);
    glBufferData(GL_ARRAY_BUFFER, kMaxSmoke * sizeof(SmokeVertex), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SmokeVertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(SmokeVertex), (void*)(sizeof(glm::vec3)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(SmokeVertex), (void*)(sizeof(glm::vec3) + sizeof(float)));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    // Create game state
    g_gameState = new GameState();
    g_gameState->setMaxLaps(3); // 3 voltas por padrão
    
    // Create records manager
    g_recordsManager = new RecordsManager();
    
    // Create HUD
    g_hud = new HUD();
    if (!g_hud->init(WINDOW_WIDTH, WINDOW_HEIGHT)) {
        std::cerr << "Warning: Failed to initialize HUD" << std::endl;
    } else {
        std::cout << "HUD initialized successfully" << std::endl;
    }
    
    // Inicializa menu
    g_menu = new Menu();
    if (!g_menu->init(WINDOW_WIDTH, WINDOW_HEIGHT)) {
        std::cerr << "Warning: Failed to initialize Menu" << std::endl;
    } else {
        std::cout << "Menu initialized successfully" << std::endl;
    }
    
    // Inicializa sistema de áudio
    g_audioManager = new AudioManager();
    if (!g_audioManager->init()) {
        std::cerr << "Warning: Failed to initialize AudioManager" << std::endl;
    } else {
        std::cout << "AudioManager initialized successfully" << std::endl;
        // Inicia música de fundo
        g_audioManager->playBackgroundMusic();
    }
    
    // Load models
    std::cout << "Loading track.obj..." << std::endl;
    g_track = new Track("assets/models/track.obj");
    
    std::cout << "Loading car.obj..." << std::endl;
    g_car = new Car("assets/models/car.obj");
    
    g_track->setScale(glm::vec3(1.0f, 1.0f, 1.0f));
    g_car->setScale(glm::vec3(0.0005f, 0.0005f, 0.0005f));
    float trackAvgY = g_track->getAvgY();
    float startY = trackAvgY + g_car->getGroundOffset();
    if (g_track) {
        float groundY = 0.0f;
        if (g_track->getGroundHeightAt(-14.7807f, 14.952f, groundY)) {
            startY = groundY + g_car->getGroundOffset();
        }
    }
    glm::vec3 startPos(-14.7807f, startY, 14.952f);
    g_car->setPosition(startPos);
    g_carPreviousPosition = startPos; // Inicializa posição anterior
    g_car->setRotation(glm::vec3(0.0f, 180.0f, 0.0f));
    
    std::cout << "Track avgY: " << trackAvgY << " | Car start: (" 
              << startPos.x << ", " << startPos.y << ", " << startPos.z << ")" << std::endl;
    
    // Mostra a posição da linha de meta
    std::cout << "\n=== INFORMAÇÕES DA PISTA ===" << std::endl;
    std::cout << "A pista principal usa o material: 'racetrack' (não é obstáculo)" << std::endl;
    float finishZ = g_track ? g_track->getFinishLineZWorld() : 14.952f;
    std::cout << "A linha de meta está na coordenada Z = " << finishZ << std::endl;
    std::cout << "Posição aproximada: (" << startPos.x << ", Y, " << finishZ << ")" << std::endl;
    std::cout << "Procure pela faixa branca/preta na pista (material: road_marking_plane)!" << std::endl;
    std::cout << "Obstáculos detectados: barreiras, cercas, postes, pilares, trailers, caminhões, etc." << std::endl;
    std::cout << "Pressione 'M' durante o jogo para mostrar sua posição atual e distância até a meta" << std::endl;
    std::cout << "===========================\n" << std::endl;
    
    // Keep default camera view (track-wide)
    g_camera->setPosition(glm::vec3(0.0f, 50.0f, 50.0f));
    g_camera->setTarget(glm::vec3(0.0f, 0.0f, 0.0f));
    float factor = kGearFactors[g_gear - 1];
    g_car->setMaxSpeed(kBaseMaxSpeed * factor);
    g_car->setAcceleration(kBaseAcceleration * factor);

    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "Initialization complete in " << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() << "ms" << std::endl;

    return true;
}

void update(float deltaTime) {
    // Se estiver no menu principal ou pausado, não atualiza o jogo
    // ========================================================================
    // Sistema de Pause/Menu
    // ========================================================================
    
    if (g_menuState == MenuState::MENU_PRINCIPAL || g_menuState == MenuState::OPCOES) {
        if (g_audioManager) {
            g_audioManager->playBackgroundMusic();
        }
        // No menu principal ou opções, não atualiza nada do jogo
        return;
    }
    if (g_menuState == MenuState::FINISHED) {
        if (g_audioManager) {
            g_audioManager->pauseSound("background");
        }
        return;
    }
    
    if (g_menuState == MenuState::PAUSE || g_gamePaused) {
        // Quando pausado, pausa o som do motor e música de fundo
        if (g_audioManager) {
            g_audioManager->pauseSound("engine");
            g_audioManager->playBackgroundMusic();
        }
        // Quando pausado, apenas atualiza efeitos visuais (partículas, screen shake)
        // mas não atualiza física do carro ou estado do jogo
        if (!g_sparks.empty()) {
            for (auto& spark : g_sparks) {
                spark.life -= deltaTime;
                float speedFactor = glm::length(spark.vel);
                float gravity = 8.0f * (1.0f - speedFactor * 0.05f);
                gravity = glm::clamp(gravity, 3.0f, 10.0f);
                spark.vel.y -= gravity * deltaTime;
                float airResistance = 0.3f + speedFactor * 0.1f;
                spark.vel *= (1.0f - airResistance * deltaTime);
                spark.pos += spark.vel * deltaTime;
            }
            g_sparks.erase(
                std::remove_if(g_sparks.begin(), g_sparks.end(),
                               [](const Spark& s) { return s.life <= 0.0f; }),
                g_sparks.end());
        }
        if (g_shakeTime > 0.0f) {
            g_shakeTime = std::max(0.0f, g_shakeTime - deltaTime);
        }
        // Atualiza sistema de áudio mesmo quando pausado
        if (g_audioManager) {
            g_audioManager->update(deltaTime);
        }
        return; // Não atualiza o resto quando pausado
    }
    
    // Retoma música de fundo e motor quando volta ao jogo
    if (g_audioManager) {
        g_audioManager->resumeSound("background");
        if (!g_audioManager->isSoundPlaying("background")) {
            g_audioManager->playBackgroundMusic();
        }
    }
    
    // Atualiza estado do jogo
    if (g_gameState) {
        g_gameState->update(deltaTime);
    }
    
    if (g_car && g_track) {
        glm::vec3 carPosBefore = g_car->getPosition();
        
        // Verifica se o carro está sobre relva (grass) - reduz velocidade
        // ====================================================================
        // Detecção de material do terreno (otimizada: verifica a cada 0.1s)
        // ====================================================================
        
        static float materialCheckTimer = 0.0f;
        static float cachedSpeedMultiplier = 1.0f;
        materialCheckTimer += deltaTime;
        
        if (materialCheckTimer >= MATERIAL_CHECK_INTERVAL) {
            materialCheckTimer = 0.0f;
            cachedSpeedMultiplier = 1.0f; // Reset para velocidade normal
            
            std::string surfaceMaterial;
            glm::vec3 currentCarPos = g_car->getPosition();
            
            // Obtém o material na posição atual do carro
            if (g_track->getMaterialAt(currentCarPos.x, currentCarPos.z, surfaceMaterial)) {
                // Verifica se é relva usando função auxiliar
                if (isGrassMaterial(surfaceMaterial)) {
                    cachedSpeedMultiplier = GRASS_SPEED_MULTIPLIER;
                    
                    // Debug: mostra quando detecta relva
                    if (g_collisionDebug) {
                        static std::string lastGrassMaterial;
                        if (surfaceMaterial != lastGrassMaterial) {
                            std::cout << "Relva detectada! Material: " << surfaceMaterial << std::endl;
                            lastGrassMaterial = surfaceMaterial;
                        }
                    }
                } else if (g_collisionDebug) {
                    // Debug: mostrar material detectado quando não é relva
                    static std::string lastMaterial;
                    static float materialDebugTimer = 0.0f;
                    materialDebugTimer += deltaTime;
                    if (surfaceMaterial != lastMaterial && materialDebugTimer > 1.0f) {
                        std::cout << "Material detectado (não é relva): " << surfaceMaterial << std::endl;
                        lastMaterial = surfaceMaterial;
                        materialDebugTimer = 0.0f;
                    }
                }
            }
        }
        
        g_car->update(deltaTime, cachedSpeedMultiplier);
        
        // Obtém a NOVA posição após o update
        glm::vec3 carPos = g_car->getPosition();
        std::string hitMaterial;
        
        // Mantém o carro pousado no terreno (pista/relva) sem afetar obstáculos
        static float groundSnapTimer = 0.0f;
        groundSnapTimer += deltaTime;
        if (groundSnapTimer >= 0.05f) {
            groundSnapTimer = 0.0f;
            float groundY = 0.0f;
            if (g_track->getGroundHeightAt(carPos.x, carPos.z, groundY)) {
                carPos.y = groundY + g_car->getGroundOffset();
            }
        }

        // Verifica colisões e limites da pista
        // Se o carro tentou sair da pista, resolveCollisions vai detectar e impedir
        bool collidedThisFrame = g_track->resolveCollisions(
            carPos, g_car->getCollisionRadius(),
            g_collisionDebug ? &hitMaterial : nullptr);
        
        // Se houve colisão (incluindo sair da pista), restaura posição anterior
        if (collidedThisFrame) {
            if (hitMaterial == "off_track") {
                // Carro tentou sair da pista - restaura posição anterior
                carPos = carPosBefore; // Volta para a posição antes do update
                g_car->stop(); // Para o carro
            } else {
                // Colisão com obstáculo - usa posição corrigida por resolveCollisions
                g_car->stop();
                
                // Calcula intensidade da explosão baseada na velocidade do carro
                float carSpeed = std::abs(g_car->getSpeed());
                float explosionIntensity = 1.0f + (carSpeed / 25.0f) * 1.5f; // 1.0 a 2.5
                
                // Toca som de colisão
                if (g_audioManager) {
                    g_audioManager->playCollisionSound(explosionIntensity);
                }
                
                // Explosão melhorada - múltiplas fases de partículas
                spawnSparks(carPos + glm::vec3(0.0f, 0.2f, 0.0f), explosionIntensity);
                
                // Screen shake baseado na intensidade
                g_shakeTime = 0.15f + explosionIntensity * 0.1f; // 0.15 a 0.4s
                g_shakeStrength = 0.8f + explosionIntensity * 0.3f; // 0.8 a 1.55
            }
            if (g_collisionDebug && !hitMaterial.empty() &&
                hitMaterial != g_lastCollisionMaterial) {
                std::cout << "Collision material: " << hitMaterial << std::endl;
                g_lastCollisionMaterial = hitMaterial;
            }
        } else {
            g_sparks.clear();
            g_smoke.clear();
            if (g_collisionDebug) {
                g_lastCollisionMaterial.clear();
            }
        }
        g_car->setPosition(carPos);
        
        // Atualiza sons do carro baseado na velocidade
        if (g_audioManager && g_car) {
            float currentSpeed = std::abs(g_car->getSpeed());
            float maxSpeed = kBaseMaxSpeed * kGearFactors[kMaxGear - 1]; // Velocidade máxima na última marcha
            const float kDrivingMinSpeed = 0.5f;
            bool ignitionPlaying = g_audioManager->isSoundPlaying("ignition");
            if (!ignitionPlaying && currentSpeed > kDrivingMinSpeed) {
                g_audioManager->playSound("driving", 0.6f, true);
            } else if (currentSpeed <= kDrivingMinSpeed) {
                g_audioManager->stopSoundAndRewind("driving");
            }
            if (!g_audioManager->isSoundPlaying("driving")) {
                g_audioManager->playEngineSound(currentSpeed, maxSpeed);
            }
        }
        
        // Detecta travagem e toca som
        static bool wasBraking = false;
        static float lastSpeed = 0.0f;
        if (g_audioManager && g_car) {
            float currentSpeed = std::abs(g_car->getSpeed());
            // Detecta travagem: velocidade diminuindo rapidamente
            bool isBraking = (currentSpeed < lastSpeed - 2.0f) && currentSpeed > 0.5f;
            if (isBraking && !wasBraking) {
                g_audioManager->playBrakeSound();
            }
            wasBraking = isBraking;
            lastSpeed = currentSpeed;
        }
        
        // Verifica se entrou na zona da linha de meta
        if (g_gameState && !g_gameState->isRaceFinished()) {
            static bool wasInFinishZone = false;
            bool inFinishZone = isInFinishLineZone(carPos);
            if (inFinishZone && !wasInFinishZone) {
                g_gameState->onFinishLineCrossed();
                // Toca som ao cruzar linha de meta
                if (g_audioManager) {
                    g_audioManager->playFinishLineSound();
                }
                // Output reduzido para melhor performance
                if (g_gameState->isRaceFinished()) {
                    // Salva recorde quando a corrida termina
                    if (g_recordsManager) {
                        int completedLaps = g_gameState->getMaxLaps(); // Número de voltas completadas
                        float totalTime = g_gameState->getElapsedTime();
                        g_recordsManager->checkAndUpdateRecord(totalTime, completedLaps);
                        std::cout << "Recorde verificado para " << completedLaps << " voltas: " 
                                  << totalTime << "s" << std::endl;
                    }
                    g_menuState = MenuState::FINISHED;
                    g_gamePaused = true;
                    if (g_car) {
                        g_car->stop();
                    }
                    if (g_audioManager) {
                        g_audioManager->stopSoundAndRewind("driving");
                    }
                    std::cout << "CORRIDA TERMINADA! Melhor volta: " 
                              << g_gameState->getBestLapTime() << "s" << std::endl;
                }
            }
            wasInFinishZone = inFinishZone;
        }
        g_carPreviousPosition = carPos; // Atualiza posição anterior
        
        // ====================================================================
        // Gera fumo do escape quando o carro está em movimento (otimizado com timer)
        // ====================================================================
        static float smokeSpawnTimer = 0.0f;
        smokeSpawnTimer += deltaTime;
        if (g_car && !g_gamePaused && smokeSpawnTimer >= 0.08f) { // Spawn a cada 0.08s (~12 vezes por segundo)
            smokeSpawnTimer = 0.0f;
            float carSpeed = g_car->getSpeed();
            glm::vec3 carForward = g_car->getForward();
            float carScale = std::max(g_car->getScale().x, g_car->getScale().z);
            spawnSmoke(carPos, carForward, carSpeed, carScale);
        }
    }
    
    // ========================================================================
    // Atualiza sistema de partículas (explosões/faíscas)
    // ========================================================================
    
    if (!g_sparks.empty()) {
        for (auto& spark : g_sparks) {
            spark.life -= deltaTime;
            
            // Física melhorada: gravidade e resistência do ar variáveis
            // Partículas mais rápidas têm menos gravidade (mais leves)
            float speedFactor = glm::length(spark.vel);
            float gravity = 8.0f * (1.0f - speedFactor * 0.05f); // Menos gravidade para partículas rápidas
            gravity = glm::clamp(gravity, 3.0f, 10.0f);
            
            spark.vel.y -= gravity * deltaTime; // Gravidade variável
            
            // Resistência do ar baseada na velocidade (partículas rápidas perdem mais velocidade)
            float airResistance = 0.3f + speedFactor * 0.1f;
            spark.vel *= (1.0f - airResistance * deltaTime);
            
            // Atualiza posição
            spark.pos += spark.vel * deltaTime;
        }
        
        // Remove partículas mortas
        g_sparks.erase(
            std::remove_if(g_sparks.begin(), g_sparks.end(),
                           [](const Spark& s) { return s.life <= 0.0f; }),
            g_sparks.end());
    }
    
    // ========================================================================
    // Atualiza sistema de fumo do escape
    // ========================================================================
    
    // Otimização: atualiza fumo de forma mais eficiente
    if (!g_smoke.empty()) {
        // Remove partículas mortas primeiro (mais eficiente)
        g_smoke.erase(
            std::remove_if(g_smoke.begin(), g_smoke.end(),
                           [](const Smoke& s) { return s.life <= 0.0f; }),
            g_smoke.end());
        
        // Atualiza apenas partículas vivas
        for (auto& smoke : g_smoke) {
            smoke.life -= deltaTime;
            
            // Física do fumo: menos gravidade, mais resistência do ar
            float gravity = 1.5f; // Gravidade muito baixa (fumo sobe)
            smoke.vel.y += gravity * deltaTime; // Fumo sobe
            
            // Resistência do ar mais forte (fumo dissipa-se)
            float airResistance = 0.8f;
            smoke.vel *= (1.0f - airResistance * deltaTime);
            
            // Tamanho cresce com o tempo (fumo expande-se)
            smoke.size += deltaTime * 0.5f;
            
            // Atualiza posição
            smoke.pos += smoke.vel * deltaTime;
        }
    }
    
    // ========================================================================
    // Atualiza screen shake (tremor de câmera)
    // ========================================================================
    
    if (g_shakeTime > 0.0f) {
        g_shakeTime = std::max(0.0f, g_shakeTime - deltaTime);
    }
    
    // ========================================================================
    // Atualiza posição da câmera (múltiplos modos)
    // ========================================================================
    
    if (g_camera && g_car) {
        glm::vec3 carPos = g_car->getPosition();
        glm::vec3 forward = g_car->getForward();
        
        glm::vec3 camPos;
        glm::vec3 camTarget;
        
        // Calcula posição da câmera baseada no modo
        switch (g_cameraMode) {
            case CameraMode::FIRST_PERSON: {
                // Vista de primeira pessoa (dentro do carro)
                camPos = carPos + glm::vec3(0.0f, 1.5f, 0.0f); // Altura dos olhos
                camTarget = carPos + forward * 20.0f + glm::vec3(0.0f, 1.5f, 0.0f);
                break;
            }
            case CameraMode::CHASE: {
                // Vista perseguidora (mais próxima e dinâmica)
                camPos = carPos - forward * 8.0f + glm::vec3(0.0f, 5.0f, 0.0f);
                camTarget = carPos + forward * 5.0f + glm::vec3(0.0f, 1.0f, 0.0f);
                break;
            }
            case CameraMode::FREE: {
                // Câmera livre controlada pelo rato
                camPos = g_freeCamPos;
                camTarget = g_freeCamPos + g_freeCamFront;
                break;
            }
            case CameraMode::THIRD_PERSON:
            default: {
                // Vista de terceira pessoa (padrão)
                camPos = carPos - forward * 15.0f + glm::vec3(0.0f, 8.0f, 0.0f);
                camTarget = carPos + glm::vec3(0.0f, 2.0f, 0.0f);
                break;
            }
        }
        
        // Aplica screen shake com decaimento suave
        if (g_shakeTime > 0.0f) {
            // Decaimento exponencial para shake mais suave
            float shakeProgress = g_shakeTime / (g_shakeTime + deltaTime * 10.0f);
            float currentStrength = g_shakeStrength * shakeProgress * shakeProgress; // Decaimento quadrático
            
            // Gera offset aleatório para o shake
            float ox = (g_rand01(g_rng) * 2.0f - 1.0f) * currentStrength;
            float oy = (g_rand01(g_rng) * 2.0f - 1.0f) * currentStrength * 0.5f; // Menos shake vertical
            float oz = (g_rand01(g_rng) * 2.0f - 1.0f) * currentStrength;
            
            camPos += glm::vec3(ox, oy, oz);
        }
        
        g_camera->setPosition(camPos);
        g_camera->setTarget(camTarget);
    }
    
    // Atualiza HUD no terminal periodicamente (reduzido para melhor performance)
    // Comentado para melhorar performance - o HUD visual já mostra tudo
    /*
    g_hudUpdateTimer += deltaTime;
    if (g_hudUpdateTimer >= kHudUpdateInterval) {
        g_hudUpdateTimer = 0.0f;
        
        // Limpa a linha anterior (usando \r para voltar ao início)
        std::cout << "\r";
        
        if (g_car && g_gameState) {
            float speed = g_car->getSpeed();
            int currentLap = g_gameState->getCurrentLap();
            float elapsedTime = g_gameState->getElapsedTime();
            int maxLaps = g_gameState->getMaxLaps();
            
            std::cout << "HUD: ";
            std::cout << "Vel: " << std::fixed << std::setprecision(1) << speed << " | ";
            std::cout << "Gear: " << g_gear << " | ";
            std::cout << "Volta: " << currentLap << "/" << maxLaps << " | ";
            std::cout << "Tempo: " << std::setprecision(2) << elapsedTime << "s";
            if (g_gameState->isRaceFinished()) {
                std::cout << " | CORRIDA TERMINADA!";
            }
            std::cout << std::flush; // Força output imediato
        }
    }
    */
}

void render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Só renderiza o jogo 3D se estiver jogando
    if (g_menuState == MenuState::JOGANDO) {
        if (!g_camera || !g_carShader || !g_track || !g_car) {
            std::cerr << "ERROR in render: missing objects" << std::endl;
            return;
        }

    glm::mat4 view = g_camera->getViewMatrix();
    glm::mat4 projection = g_camera->getProjectionMatrix(WINDOW_WIDTH, WINDOW_HEIGHT);

    // Diagnostic quad desabilitado para melhor performance
    // (Descomente se precisar debugar visibilidade)
    // if (debugShader && debugVAO != 0) { ... }

    // Render track
    g_trackShader->use();
    g_trackShader->setMat4("view", view);
    g_trackShader->setMat4("projection", projection);
    g_trackShader->setMat4("model", g_track->getModelMatrix());
    g_trackShader->setVec3("lightPos", glm::vec3(10.0f, 10.0f, 10.0f));
    g_trackShader->setVec3("viewPos", g_camera->getPosition());
    g_trackShader->setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));
    g_trackShader->setInt("texture1", 0);
    
    // Verificações de erro removidas para melhor performance
    g_track->draw(g_trackShader->ID);
    drawFinishLineChecker();

    // Render car
    g_carShader->use();
    g_carShader->setMat4("view", view);
    g_carShader->setMat4("projection", projection);
    g_carShader->setMat4("model", g_car->getModelMatrix());
    g_carShader->setVec3("lightPos", glm::vec3(10.0f, 10.0f, 10.0f));
    g_carShader->setVec3("viewPos", g_camera->getPosition());
    g_carShader->setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));
    g_carShader->setInt("texture1", 0);
    g_carShader->setInt("metallicMap", 1);
    g_carShader->setInt("roughnessMap", 2);
    
    // Verificações de erro removidas para melhor performance
    g_car->draw(g_carShader->ID);

    if (g_sparkShader && g_sparkVAO != 0 && !g_sparks.empty()) {
        std::vector<SparkVertex> verts;
        verts.reserve(g_sparks.size());
        for (const auto& spark : g_sparks) {
            verts.push_back(SparkVertex{spark.pos, spark.life});
        }

        glBindBuffer(GL_ARRAY_BUFFER, g_sparkVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(SparkVertex), verts.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        g_sparkShader->use();
        g_sparkShader->setMat4("view", view);
        g_sparkShader->setMat4("projection", projection);
        glBindVertexArray(g_sparkVAO);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(verts.size()));
        glBindVertexArray(0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    
    // ========================================================================
    // Renderiza fumo do escape
    // ========================================================================
    
    if (g_smokeShader && g_smokeVAO != 0 && !g_smoke.empty()) {
        std::vector<SmokeVertex> verts;
        verts.reserve(g_smoke.size());
        for (const auto& smoke : g_smoke) {
            verts.push_back(SmokeVertex{smoke.pos, smoke.life, smoke.size});
        }

        glBindBuffer(GL_ARRAY_BUFFER, g_smokeVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(SmokeVertex), verts.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glEnable(GL_BLEND);
        glEnable(GL_PROGRAM_POINT_SIZE); // Necessário para gl_PointSize funcionar
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // Blending normal para fumo
        glDepthMask(GL_FALSE); // Permite que o fumo seja renderizado sobre outros objetos
        g_smokeShader->use();
        g_smokeShader->setMat4("view", view);
        g_smokeShader->setMat4("projection", projection);
        glBindVertexArray(g_smokeVAO);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(verts.size()));
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glDisable(GL_PROGRAM_POINT_SIZE);
        glDisable(GL_BLEND);
    }
    } // Fim do bloco de renderização do jogo 3D (só quando JOGANDO)
    
    // ========================================================================
    // Renderiza HUD (sobreposto na cena) - só quando jogando
    // ========================================================================
    
    if (g_hud && g_car && g_gameState && g_menuState == MenuState::JOGANDO) {
        float speed = g_car->getSpeed();
        int currentLap = g_gameState->getCurrentLap();
        int maxLaps = g_gameState->getMaxLaps();
        float elapsedTime = g_gameState->getElapsedTime();
        float bestLapTime = g_gameState->getBestLapTime();
        bool raceFinished = g_gameState->isRaceFinished() && g_menuState == MenuState::JOGANDO;
        
        g_hud->render(speed, g_gear, currentLap, maxLaps, 
                     elapsedTime, bestLapTime, raceFinished);
    }
    
    // ========================================================================
    // Renderiza Menu (sobreposto na cena quando necessário)
    // ========================================================================
    
    if (g_menu) {
        int currentLap = g_gameState ? g_gameState->getCurrentLap() : 0;
        int maxLaps = g_gameState ? g_gameState->getMaxLaps() : 3;
        float elapsedTime = g_gameState ? g_gameState->getElapsedTime() : 0.0f;
        
        // Debug: imprime estado do menu na primeira vez
        static bool firstRender = true;
        if (firstRender) {
            std::cout << "Menu::render chamado! Estado: " << static_cast<int>(g_menuState) << std::endl;
            firstRender = false;
        }
        
        g_menu->render(g_menuState, currentLap, maxLaps, elapsedTime, g_recordsManager);
    } else {
        static bool errorPrinted = false;
        if (!errorPrinted) {
            std::cerr << "Menu::render: g_menu é nullptr!" << std::endl;
            errorPrinted = true;
        }
    }

    glfwSwapBuffers(g_window);
}


void cleanup() {
    if (g_hud) {
        g_hud->cleanup();
        delete g_hud;
        g_hud = nullptr;
    }
    if (g_menu) {
        g_menu->cleanup();
        delete g_menu;
        g_menu = nullptr;
    }
    if (g_audioManager) {
        g_audioManager->cleanup();
        delete g_audioManager;
        g_audioManager = nullptr;
    }
    delete g_car;
    delete g_track;
    delete g_gameState;
    delete g_recordsManager;
    delete g_carShader;
    delete g_trackShader;
    delete g_sparkShader;
    delete g_smokeShader;
    delete g_camera;

    if (g_sparkVAO != 0) glDeleteVertexArrays(1, &g_sparkVAO);
    if (g_sparkVBO != 0) glDeleteBuffers(1, &g_sparkVBO);
    if (g_smokeVAO != 0) glDeleteVertexArrays(1, &g_smokeVAO);
    if (g_smokeVBO != 0) glDeleteBuffers(1, &g_smokeVBO);

    glfwDestroyWindow(g_window);
    glfwTerminate();
}

int main() {
    auto app_start = std::chrono::high_resolution_clock::now();
    std::cout << "Starting Car Racing 3D..." << std::endl;

    if (!initGLFW()) {
        return -1;
    }

    if (!initGLEW()) {
        glfwTerminate();
        return -1;
    }

    if (!initGame()) {
        cleanup();
        return -1;
    }
    std::cout << "=== WINDOW VISIBLE - Rendering started ===" << std::endl;

    // Game loop - render continuously (press ESC to close)
    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(g_window)) {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastTime);
        lastTime = currentTime;
        
        // Limita deltaTime para evitar problemas de física com framerate muito alto
        deltaTime = std::min(deltaTime, 0.1f); // Máximo 100ms por frame

        update(deltaTime);
        render();

        glfwPollEvents();
    }

    cleanup();
    auto app_end = std::chrono::high_resolution_clock::now();
    std::cout << "Car Racing 3D ended" << std::endl;
    std::cout << "Total runtime: " << std::chrono::duration_cast<std::chrono::milliseconds>(app_end - app_start).count() << "ms" << std::endl;
    return 0;
}
