#pragma once

#include <glm/glm.hpp>
#include <string>

/**
 * Classe para renderizar HUD (Heads-Up Display) na tela
 * Renderiza informações do jogo como velocidade, mudança, voltas, tempo
 */
class HUD {
public:
    HUD();
    ~HUD();
    
    /**
     * Inicializa o sistema de HUD
     * @param windowWidth Largura da janela
     * @param windowHeight Altura da janela
     * @return true se inicializado com sucesso
     */
    bool init(int windowWidth, int windowHeight);
    
    /**
     * Renderiza o HUD na tela
     * @param speed Velocidade atual do carro
     * @param gear Mudança (gear) atual
     * @param currentLap Volta atual
     * @param maxLaps Número máximo de voltas
     * @param elapsedTime Tempo decorrido
     * @param bestLapTime Melhor tempo de volta
     * @param raceFinished Se a corrida terminou
     */
    void render(float speed, int gear, int currentLap, int maxLaps,
                float elapsedTime, float bestLapTime, bool raceFinished);
    
    /**
     * Limpa recursos do HUD
     */
    void cleanup();
    
    /**
     * Atualiza dimensões da janela
     */
    void setWindowSize(int width, int height);

private:
    // ========================================================================
    // RECURSOS OPENGL
    // ========================================================================
    
    unsigned int hudVAO;
    unsigned int hudVBO;
    unsigned int shaderProgram;
    
    // ========================================================================
    // CACHE DE UNIFORM LOCATIONS (para evitar glGetUniformLocation a cada frame)
    // ========================================================================
    
    int screenSizeLoc;
    int colorLoc;
    int alphaLoc;
    
    // ========================================================================
    // DIMENSÕES
    // ========================================================================
    
    int windowWidth;
    int windowHeight;
    
    // ========================================================================
    // FUNÇÕES AUXILIARES
    // ========================================================================
    
    /**
     * Cria um shader simples para o HUD
     */
    bool createShader();
    
    /**
     * Renderiza um quad na posição especificada com cor
     */
    void renderQuad(float x, float y, float width, float height, const glm::vec3& color);
    
    /**
     * Renderiza um quad na posição especificada com cor e transparência
     */
    void renderQuad(float x, float y, float width, float height, 
                    const glm::vec3& color, float alpha);
    
    /**
     * Renderiza texto numérico simples (usando quads coloridos)
     */
    void renderNumber(float x, float y, float size, int number, const glm::vec3& color);
    
    /**
     * Renderiza texto simples usando quads (implementação básica)
     */
    void renderText(float x, float y, float size, const std::string& text, const glm::vec3& color);
    
    /**
     * Renderiza texto simples de forma mais legível (versão melhorada)
     */
    void renderSimpleText(float x, float y, float size, const std::string& text, const glm::vec3& color);
    
    /**
     * Renderiza um dígito (0-9) usando padrão simplificado
     */
    void renderDigit(float x, float y, float width, float height, float lineWidth, int digit, const glm::vec3& color);
};

