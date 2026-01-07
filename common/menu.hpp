#pragma once

#include <glm/glm.hpp>
#include <string>

/**
 * Estados do menu/jogo
 */
enum class MenuState {
    MENU_PRINCIPAL,  // Menu principal (início)
    JOGANDO,         // Jogo em execução
    PAUSE,           // Jogo pausado (menu de pause)
    OPCOES,          // Menu de opções
    FINISHED         // Corrida terminada
};

/**
 * Classe para renderizar e gerenciar menus do jogo
 * Renderiza menus visuais na tela usando quads (similar ao HUD)
 */
class Menu {
public:
    Menu();
    ~Menu();
    
    /**
     * Inicializa o sistema de menu
     * @param windowWidth Largura da janela
     * @param windowHeight Altura da janela
     * @return true se inicializado com sucesso
     */
    bool init(int windowWidth, int windowHeight);
    
    /**
     * Renderiza o menu atual na tela
     * @param state Estado atual do menu
     * @param currentLap Volta atual (para menu de pause)
     * @param maxLaps Número máximo de voltas (para menu de pause)
     * @param elapsedTime Tempo decorrido (para menu de pause)
     * @param recordsManager Ponteiro para o gerenciador de recordes (para menu de opções)
     */
    void render(MenuState state, int currentLap = 0, int maxLaps = 3, float elapsedTime = 0.0f, void* recordsManager = nullptr);
    
    /**
     * Processa input de navegação no menu
     * @param key Tecla pressionada
     * @param action Ação (PRESS, RELEASE, REPEAT)
     * @param currentState Estado atual do menu (modificado se necessário)
     * @return true se o input foi processado pelo menu
     */
    bool handleInput(int key, int action, MenuState& currentState);
    
    /**
     * Limpa recursos do menu
     */
    void cleanup();
    
    /**
     * Atualiza dimensões da janela
     */
    void setWindowSize(int width, int height);
    
    /**
     * Obtém o índice do item selecionado no menu atual
     */
    int getSelectedIndex() const { return selectedIndex; }
    
    /**
     * Reseta a seleção do menu
     */
    void resetSelection() { selectedIndex = 0; }
    
    /**
     * Verifica se deve reiniciar o jogo ao sair do pause
     */
    bool shouldResetOnResume() const { return shouldResetOnResumeFlag; }

private:
    // ========================================================================
    // RECURSOS OPENGL
    // ========================================================================
    
    unsigned int menuVAO;
    unsigned int menuVBO;
    unsigned int shaderProgram;
    
    // ========================================================================
    // CACHE DE UNIFORM LOCATIONS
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
    // ESTADO DO MENU
    // ========================================================================
    
    int selectedIndex;  // Índice do item selecionado no menu atual
    bool shouldResetOnResumeFlag;  // Flag para indicar se deve reiniciar ao sair do pause
    
    // ========================================================================
    // FUNÇÕES AUXILIARES
    // ========================================================================
    
    /**
     * Cria um shader simples para o menu (reutiliza shader do HUD)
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
     * Renderiza texto simples usando quads (similar ao HUD)
     */
    void renderText(float x, float y, float size, const std::string& text, const glm::vec3& color);
    
    /**
     * Renderiza um dígito (0-9) usando padrão simplificado
     */
    void renderDigit(float x, float y, float width, float height, float lineWidth, int digit, const glm::vec3& color);
    
    /**
     * Renderiza uma letra (A-Z) usando padrões de linhas
     */
    void renderLetter(float x, float y, float width, float height, float lineThickness, char letter, const glm::vec3& color);
    
    /**
     * Calcula a largura total de um texto renderizado
     */
    float getTextWidth(float size, const std::string& text);
    
    /**
     * Renderiza número usando dígitos
     */
    void renderNumber(float x, float y, float size, int number, const glm::vec3& color);
    
    /**
     * Renderiza tempo formatado (MM:SS.mm)
     */
    void renderTime(float x, float y, float size, float time, const glm::vec3& color);
    
    /**
     * Renderiza menu principal
     */
    void renderMainMenu();
    
    /**
     * Renderiza menu de pause
     */
    void renderPauseMenu(int currentLap, int maxLaps, float elapsedTime);

    /**
     * Renderiza menu de corrida terminada
     */
    void renderFinishMenu(int currentLap, int maxLaps, float elapsedTime);
    
    /**
     * Renderiza menu de opções
     */
    void renderOptionsMenu(void* recordsManager = nullptr);
};
