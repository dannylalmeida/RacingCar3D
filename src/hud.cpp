#include "../common/hud.hpp"
#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace {
    // Constantes do HUD
    constexpr float HUD_PADDING = 25.0f;
    constexpr float HUD_PANEL_WIDTH = 320.0f; // Aumentado para caber números
    constexpr float HUD_PANEL_HEIGHT = 200.0f; // Aumentado para melhor visual
    constexpr float BAR_WIDTH = 220.0f; // Aumentado
    constexpr float BAR_HEIGHT = 22.0f; // Aumentado
    constexpr float BAR_SPACING = 38.0f; // Aumentado
    constexpr float TEXT_SIZE = 16.0f; // Aumentado para melhor legibilidade
    constexpr float TEXT_OFFSET_X = 230.0f; // Offset para colocar texto à direita da barra
    constexpr float BAR_OFFSET_X = 30.0f; // Offset interno das barras
}

// ============================================================================
// CONSTRUTOR E DESTRUTOR
// ============================================================================

HUD::HUD()
    : hudVAO(0), hudVBO(0), shaderProgram(0),
      screenSizeLoc(-1), colorLoc(-1), alphaLoc(-1),
      windowWidth(1280), windowHeight(720) {
}

HUD::~HUD() {
    cleanup();
}

// ============================================================================
// INICIALIZAÇÃO
// ============================================================================

/**
 * Inicializa o sistema de HUD
 */
bool HUD::init(int width, int height) {
    windowWidth = width;
    windowHeight = height;
    
    // Cria shader para o HUD
    if (!createShader()) {
        std::cerr << "Failed to create HUD shader" << std::endl;
        return false;
    }
    
    // Cria VAO e VBO para quads do HUD (buffer dinâmico)
    glGenVertexArrays(1, &hudVAO);
    glGenBuffers(1, &hudVBO);
    
    glBindVertexArray(hudVAO);
    glBindBuffer(GL_ARRAY_BUFFER, hudVBO);
    
    // Cria buffer com tamanho suficiente para um quad (6 vertices * 4 componentes)
    glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    
    // Atributo de posição
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    
    // Atributo de coordenada de textura
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    
    glBindVertexArray(0);
    
    return true;
}

// ============================================================================
// RENDERIZAÇÃO
// ============================================================================

/**
 * Renderiza o HUD completo na tela
 */
void HUD::render(float speed, int gear, int currentLap, int maxLaps,
                float elapsedTime, float bestLapTime, bool raceFinished) {
    (void)bestLapTime; // Reservado para uso futuro
    
    // Verifica se o shader foi criado
    if (shaderProgram == 0) {
        std::cerr << "HUD: Shader program not initialized!" << std::endl;
        return;
    }
    
    // Guarda estado OpenGL
    GLboolean depthTestEnabled;
    glGetBooleanv(GL_DEPTH_TEST, &depthTestEnabled);
    glDisable(GL_DEPTH_TEST);
    
    // Usa shader do HUD
    glUseProgram(shaderProgram);
    
    // Passa uniformes para o shader (usa cache)
    if (screenSizeLoc >= 0) {
        glUniform2f(screenSizeLoc, static_cast<float>(windowWidth), static_cast<float>(windowHeight));
    }
    
    // Configura blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // ========================================================================
    // Renderiza painel principal (canto superior esquerdo)
    // ========================================================================
    
    float panelX = HUD_PADDING;
    float panelY = windowHeight - HUD_PADDING - HUD_PANEL_HEIGHT;
    
    // Fundo do painel (gradiente escuro elegante)
    renderQuad(panelX, panelY, HUD_PANEL_WIDTH, HUD_PANEL_HEIGHT, 
               glm::vec3(0.08f, 0.1f, 0.15f), 0.92f); // Azul escuro elegante
    
    // Borda externa (brilhante)
    float outerBorder = 4.0f;
    glm::vec3 outerColor(0.4f, 0.6f, 0.9f); // Azul brilhante
    renderQuad(panelX - outerBorder, panelY - outerBorder, 
               HUD_PANEL_WIDTH + 2*outerBorder, outerBorder, 
               outerColor, 1.0f); // Topo externo
    renderQuad(panelX - outerBorder, panelY + HUD_PANEL_HEIGHT, 
               HUD_PANEL_WIDTH + 2*outerBorder, outerBorder, 
               outerColor, 1.0f); // Base externa
    renderQuad(panelX - outerBorder, panelY, 
               outerBorder, HUD_PANEL_HEIGHT, 
               outerColor, 1.0f); // Esquerda externa
    renderQuad(panelX + HUD_PANEL_WIDTH, panelY, 
               outerBorder, HUD_PANEL_HEIGHT, 
               outerColor, 1.0f); // Direita externa
    
    // Borda interna (subtle)
    float innerBorder = 2.0f;
    glm::vec3 innerColor(0.2f, 0.3f, 0.5f); // Azul médio
    renderQuad(panelX, panelY + HUD_PANEL_HEIGHT - innerBorder, 
               HUD_PANEL_WIDTH, innerBorder, 
               innerColor, 1.0f); // Topo interno
    renderQuad(panelX, panelY, 
               HUD_PANEL_WIDTH, innerBorder, 
               innerColor, 1.0f); // Base interna
    renderQuad(panelX, panelY, 
               innerBorder, HUD_PANEL_HEIGHT, 
               innerColor, 1.0f); // Esquerda interna
    renderQuad(panelX + HUD_PANEL_WIDTH - innerBorder, panelY, 
               innerBorder, HUD_PANEL_HEIGHT, 
               innerColor, 1.0f); // Direita interna
    
    // ========================================================================
    // Barra de velocidade (verde)
    // ========================================================================
    
    float speedBarX = panelX + BAR_OFFSET_X;
    float speedBarY = panelY + HUD_PANEL_HEIGHT - 55.0f;
    float maxSpeed = 25.0f;
    float speedRatio = std::min(std::abs(speed) / maxSpeed, 1.0f);
    
    // Fundo da barra (cinza escuro mais visível)
    renderQuad(speedBarX, speedBarY, BAR_WIDTH, BAR_HEIGHT, 
               glm::vec3(0.15f, 0.15f, 0.15f), 1.0f);
    
    // Barra de velocidade (verde, varia com velocidade)
    glm::vec3 speedColor = glm::vec3(0.0f, 0.9f, 0.2f); // Verde brilhante
    if (speedRatio > 0.8f) {
        speedColor = glm::vec3(1.0f, 0.1f, 0.1f); // Vermelho em alta velocidade
    } else if (speedRatio > 0.5f) {
        speedColor = glm::vec3(1.0f, 0.8f, 0.0f); // Amarelo em velocidade média
    }
    renderQuad(speedBarX, speedBarY, BAR_WIDTH * speedRatio, BAR_HEIGHT, 
               speedColor, 1.0f);
    
    // Mostra valor de velocidade (texto)
    std::stringstream ss;
    ss << std::fixed << std::setprecision(1) << std::abs(speed);
    std::string speedText = ss.str();
    float textY = speedBarY + (BAR_HEIGHT - TEXT_SIZE) / 2.0f;
    renderSimpleText(speedBarX + TEXT_OFFSET_X, textY, TEXT_SIZE, speedText, glm::vec3(1.0f, 1.0f, 1.0f));
    
    // ========================================================================
    // Indicador de mudança (gear)
    // ========================================================================
    
    float gearBarX = speedBarX;
    float gearBarY = speedBarY - BAR_SPACING;
    
    // Fundo da barra
    renderQuad(gearBarX, gearBarY, BAR_WIDTH, BAR_HEIGHT, 
               glm::vec3(0.15f, 0.15f, 0.15f), 1.0f);
    
    // Barra de gear (azul brilhante)
    float gearRatio = static_cast<float>(gear) / 5.0f;
    renderQuad(gearBarX, gearBarY, BAR_WIDTH * gearRatio, BAR_HEIGHT, 
               glm::vec3(0.2f, 0.6f, 1.0f), 1.0f);
    
    // ========================================================================
    // Indicador de voltas
    // ========================================================================
    
    float lapBarX = gearBarX;
    float lapBarY = gearBarY - BAR_SPACING;
    
    // Fundo da barra
    renderQuad(lapBarX, lapBarY, BAR_WIDTH, BAR_HEIGHT, 
               glm::vec3(0.15f, 0.15f, 0.15f), 1.0f);
    
    // Barra de voltas (amarelo brilhante)
    float lapRatio = static_cast<float>(currentLap) / static_cast<float>(maxLaps);
    renderQuad(lapBarX, lapBarY, BAR_WIDTH * lapRatio, BAR_HEIGHT, 
               glm::vec3(1.0f, 0.85f, 0.0f), 1.0f);
    
    // Mostra valor de voltas (texto)
    std::string lapText = std::to_string(currentLap) + "/" + std::to_string(maxLaps);
    float lapTextY = lapBarY + (BAR_HEIGHT - TEXT_SIZE) / 2.0f;
    renderSimpleText(lapBarX + TEXT_OFFSET_X, lapTextY, TEXT_SIZE, lapText, glm::vec3(1.0f, 1.0f, 1.0f));
    
    // ========================================================================
    // Indicador de tempo (barra de progresso baseada no tempo)
    // ========================================================================
    
    float timeBarX = lapBarX;
    float timeBarY = lapBarY - BAR_SPACING;
    
    // Fundo da barra
    renderQuad(timeBarX, timeBarY, BAR_WIDTH, BAR_HEIGHT, 
               glm::vec3(0.15f, 0.15f, 0.15f), 1.0f);
    
    // Barra de tempo (roxo/magenta) - usa uma função periódica para visualização
    float timeRatio = std::fmod(elapsedTime / 60.0f, 1.0f); // 60 segundos = 100%
    renderQuad(timeBarX, timeBarY, BAR_WIDTH * timeRatio, BAR_HEIGHT, 
               glm::vec3(0.9f, 0.2f, 1.0f), 1.0f);
    
    // Mostra valor de tempo (texto)
    std::stringstream timeSS;
    timeSS << std::fixed << std::setprecision(1) << elapsedTime << "s";
    std::string timeText = timeSS.str();
    float timeTextY = timeBarY + (BAR_HEIGHT - TEXT_SIZE) / 2.0f;
    renderSimpleText(timeBarX + TEXT_OFFSET_X, timeTextY, TEXT_SIZE, timeText, glm::vec3(1.0f, 1.0f, 1.0f));
    
    // ========================================================================
    // Indicador de corrida terminada (vermelho piscante)
    // ========================================================================
    
    if (raceFinished) {
        float finishX = windowWidth / 2.0f - 150.0f;
        float finishY = windowHeight / 2.0f - 25.0f;
        float alpha = 0.8f + 0.2f * std::sin(elapsedTime * 5.0f); // Pisca
        renderQuad(finishX, finishY, 300.0f, 50.0f, 
                   glm::vec3(1.0f, 0.0f, 0.0f), alpha);
    }
    
    // Restaura estado OpenGL
    if (depthTestEnabled) {
        glEnable(GL_DEPTH_TEST);
    }
    glDisable(GL_BLEND);
}

// ============================================================================
// FUNÇÕES AUXILIARES
// ============================================================================

/**
 * Renderiza um quad na posição especificada
 */
void HUD::renderQuad(float x, float y, float width, float height, 
                     const glm::vec3& color, float alpha) {
    // Passa parâmetros para o shader (usa cache)
    if (colorLoc >= 0) {
        glUniform3fv(colorLoc, 1, &color[0]);
    }
    if (alphaLoc >= 0) {
        glUniform1f(alphaLoc, alpha);
    }
    
    // Inverte Y para coordenadas OpenGL (0,0 está no canto inferior esquerdo)
    float yBottom = windowHeight - y - height;
    float yTop = windowHeight - y;
    
    // Cria vertices do quad em coordenadas de tela (já com Y invertido)
    float vertices[] = {
        x, yBottom,        0.0f, 1.0f, // Canto inferior esquerdo
        x + width, yBottom, 1.0f, 1.0f, // Canto inferior direito
        x + width, yTop,   1.0f, 0.0f, // Canto superior direito
        x, yBottom,        0.0f, 1.0f, // Repete para segundo triângulo
        x + width, yTop,   1.0f, 0.0f,
        x, yTop,           0.0f, 0.0f  // Canto superior esquerdo
    };
    
    // Upload vertices para o VBO (usa glBufferSubData para ser mais rápido)
    glBindVertexArray(hudVAO);
    glBindBuffer(GL_ARRAY_BUFFER, hudVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    
    // Renderiza o quad (atributos já estão configurados no init)
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

/**
 * Cria shader simples para o HUD
 */
bool HUD::createShader() {
    // Vertex shader source
    const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

uniform vec2 screenSize;

out vec2 TexCoord;

void main() {
    vec2 pos = (aPos / screenSize) * 2.0 - 1.0;
    gl_Position = vec4(pos, 0.0, 1.0);
    TexCoord = aTexCoord;
}
)";
    
    // Fragment shader source
    const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform vec3 color;
uniform float alpha;

void main() {
    FragColor = vec4(color, alpha);
}
)";
    
    // Compila vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "HUD Vertex shader compilation failed: " << infoLog << std::endl;
        glDeleteShader(vertexShader);
        return false;
    }
    
    // Compila fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "HUD Fragment shader compilation failed: " << infoLog << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }
    
    // Link shader program
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "HUD Shader program linking failed: " << infoLog << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        glDeleteProgram(shaderProgram);
        return false;
    }
    
    // Limpa shaders (já linkados)
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    // Cache uniform locations (evita glGetUniformLocation a cada frame)
    screenSizeLoc = glGetUniformLocation(shaderProgram, "screenSize");
    colorLoc = glGetUniformLocation(shaderProgram, "color");
    alphaLoc = glGetUniformLocation(shaderProgram, "alpha");
    
    return true;
}

/**
 * Limpa recursos do HUD
 */
void HUD::cleanup() {
    if (hudVAO != 0) {
        glDeleteVertexArrays(1, &hudVAO);
        hudVAO = 0;
    }
    if (hudVBO != 0) {
        glDeleteBuffers(1, &hudVBO);
        hudVBO = 0;
    }
    if (shaderProgram != 0) {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }
}

/**
 * Atualiza dimensões da janela
 */
void HUD::setWindowSize(int width, int height) {
    windowWidth = width;
    windowHeight = height;
}

// Funções de renderização de texto
void HUD::renderNumber(float x, float y, float size, int number, const glm::vec3& color) {
    renderSimpleText(x, y, size, std::to_string(number), color);
}

void HUD::renderText(float x, float y, float size, const std::string& text, const glm::vec3& color) {
    renderSimpleText(x, y, size, text, color);
}

void HUD::renderSimpleText(float x, float y, float size, const std::string& text, const glm::vec3& color) {
    float charWidth = size * 0.5f;
    float charHeight = size;
    float spacing = size * 0.12f;
    
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        float charX = x + i * (charWidth + spacing);
        float charY = y;
        
        if (c == ' ' || c == '\t') {
            continue; // Pula espaços
        }
        
        if (c >= '0' && c <= '9') {
            // Renderiza números usando display 7-segmentos
            renderDigit(charX, charY, charWidth, charHeight, size * 0.1f, c - '0', color);
        } else if (c == '.') {
            // Ponto decimal - pequeno quad na base
            float dotSize = size * 0.25f;
            renderQuad(charX + charWidth / 2.0f - dotSize / 2.0f, 
                      charY, dotSize, dotSize, color, 1.0f);
        } else if (c == '/') {
            // Barra diagonal - dois retângulos
            float barWidth = size * 0.12f;
            float offset = charWidth * 0.2f;
            renderQuad(charX + offset, charY + charHeight * 0.7f, barWidth, charHeight * 0.3f, color, 1.0f);
            renderQuad(charX + charWidth - offset - barWidth, charY, barWidth, charHeight * 0.3f, color, 1.0f);
        } else if (c == 's' || c == 'S') {
            // S - três linhas horizontais
            float lineH = size * 0.12f;
            renderQuad(charX, charY + charHeight - lineH, charWidth, lineH, color, 1.0f);
            renderQuad(charX, charY + charHeight/2 - lineH/2, charWidth, lineH, color, 1.0f);
            renderQuad(charX, charY, charWidth, lineH, color, 1.0f);
        }
    }
}

void HUD::renderDigit(float x, float y, float width, float height, float segThickness, int digit, const glm::vec3& color) {
    // Display 7-segmentos para renderizar números legíveis
    // NOTA: As coordenadas Y já estão invertidas no renderQuad, então usamos coordenadas normais aqui
    float w = width;
    float h = height;
    float t = segThickness; // Espessura dos segmentos
    float gap = t * 0.5f; // Espaçamento entre segmentos
    
    // Define quais segmentos devem ser ligados para cada dígito (7-segmentos)
    // Segmentos: a=top, b=top-right, c=bottom-right, d=bottom, e=bottom-left, f=top-left, g=middle
    bool segments[10][7] = {
        {1,1,1,1,1,1,0}, // 0
        {0,1,1,0,0,0,0}, // 1
        {1,1,0,1,1,0,1}, // 2
        {1,1,1,1,0,0,1}, // 3
        {0,1,1,0,0,1,1}, // 4
        {1,0,1,1,0,1,1}, // 5
        {1,0,1,1,1,1,1}, // 6
        {1,1,1,0,0,0,0}, // 7
        {1,1,1,1,1,1,1}, // 8
        {1,1,1,1,0,1,1}  // 9
    };
    
    bool* seg = segments[digit];
    
    // renderQuad já inverte Y, então usamos coordenadas normais de janela (y=0 no topo)
    // Segmento a (topo do dígito) - renderiza no topo (y)
    if (seg[0]) {
        renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f);
    }
    // Segmento d (bottom do dígito) - renderiza no bottom (y + h - t)
    if (seg[3]) {
        renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f);
    }
    // Segmento b (top-right) - parte superior direita
    if (seg[1]) {
        renderQuad(x + w - t, y + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento c (bottom-right) - parte inferior direita
    if (seg[2]) {
        renderQuad(x + w - t, y + h/2 + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento f (top-left) - parte superior esquerda
    if (seg[5]) {
        renderQuad(x, y + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento e (bottom-left) - parte inferior esquerda
    if (seg[4]) {
        renderQuad(x, y + h/2 + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento g (middle) - meio do dígito
    if (seg[6]) {
        renderQuad(x + gap, y + h/2 - t/2, w - 2*gap, t, color, 1.0f);
    }
}

