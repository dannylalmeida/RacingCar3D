#include "../common/menu.hpp"
#include "../common/records.hpp"
#include "../common/audio.hpp"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <vector>

// Declaração externa do AudioManager (definido em main.cpp)
extern AudioManager* g_audioManager;

namespace {
    // Constantes do menu
    constexpr float MENU_PADDING = 50.0f;
    constexpr float MENU_PANEL_WIDTH = 500.0f; // Aumentado para ser maior
    constexpr float MENU_PANEL_HEIGHT = 600.0f; // Aumentado para ser maior
    constexpr float MENU_ITEM_HEIGHT = 60.0f;
    constexpr float MENU_ITEM_SPACING = 40.0f; // Aumentado para mais espaçamento entre botões
    constexpr float MENU_TEXT_SIZE = 32.0f;
    constexpr float MENU_TITLE_SIZE = 48.0f;
    constexpr float MENU_SELECTOR_WIDTH = 8.0f;
}

// ============================================================================
// CONSTRUTOR E DESTRUTOR
// ============================================================================

Menu::Menu()
    : menuVAO(0), menuVBO(0), shaderProgram(0),
      screenSizeLoc(-1), colorLoc(-1), alphaLoc(-1),
      windowWidth(1280), windowHeight(720), selectedIndex(0), shouldResetOnResumeFlag(false) {
}

Menu::~Menu() {
    cleanup();
}

// ============================================================================
// INICIALIZAÇÃO
// ============================================================================

bool Menu::init(int width, int height) {
    windowWidth = width;
    windowHeight = height;
    
    std::cout << "=== Menu::init: Inicializando menu ===" << std::endl;
    std::cout << "Dimensões: " << width << "x" << height << std::endl;
    
    // Cria shader para o menu
    if (!createShader()) {
        std::cerr << "ERROR: Failed to create Menu shader" << std::endl;
        return false;
    }
    
    std::cout << "Shader criado: shaderProgram = " << shaderProgram << std::endl;
    std::cout << "Uniform locations: screenSize=" << screenSizeLoc << ", color=" << colorLoc << ", alpha=" << alphaLoc << std::endl;
    
    // Cria VAO e VBO para quads do menu
    glGenVertexArrays(1, &menuVAO);
    glGenBuffers(1, &menuVBO);
    
    if (menuVAO == 0 || menuVBO == 0) {
        std::cerr << "ERROR: Failed to create Menu VAO/VBO" << std::endl;
        return false;
    }
    
    std::cout << "VAO = " << menuVAO << ", VBO = " << menuVBO << std::endl;
    
    glBindVertexArray(menuVAO);
    glBindBuffer(GL_ARRAY_BUFFER, menuVBO);
    
    // Cria buffer com tamanho suficiente para um quad
    glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    
    // Atributo de posição
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    
    // Atributo de coordenada de textura
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    
    glBindVertexArray(0);
    
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "ERROR: OpenGL error during Menu init: " << err << std::endl;
        return false;
    }
    
    std::cout << "=== Menu::init: SUCESSO ===" << std::endl;
    
    return true;
}

// ============================================================================
// RENDERIZAÇÃO
// ============================================================================

void Menu::render(MenuState state, int currentLap, int maxLaps, float elapsedTime, void* recordsManager) {
    // Verifica se o shader foi criado
    if (shaderProgram == 0) {
        static bool errorPrinted = false;
        if (!errorPrinted) {
            std::cerr << "Menu::render ERROR: Shader program = 0!" << std::endl;
            errorPrinted = true;
        }
        return;
    }
    
    if (menuVAO == 0) {
        static bool errorPrinted = false;
        if (!errorPrinted) {
            std::cerr << "Menu::render ERROR: VAO = 0!" << std::endl;
            errorPrinted = true;
        }
        return;
    }
    
    // Guarda estado OpenGL
    GLboolean depthTestEnabled;
    GLboolean blendEnabled;
    GLboolean cullEnabled;
    glGetBooleanv(GL_DEPTH_TEST, &depthTestEnabled);
    glGetBooleanv(GL_BLEND, &blendEnabled);
    glGetBooleanv(GL_CULL_FACE, &cullEnabled);
    
    // Configura estado OpenGL para renderização 2D
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Usa shader do menu
    glUseProgram(shaderProgram);
    
    // Passa uniformes para o shader
    if (screenSizeLoc >= 0) {
        glUniform2f(screenSizeLoc, static_cast<float>(windowWidth), static_cast<float>(windowHeight));
    }
    
    // Renderiza menu baseado no estado
    switch (state) {
        case MenuState::MENU_PRINCIPAL:
            renderMainMenu();
            break;
        case MenuState::PAUSE:
            renderPauseMenu(currentLap, maxLaps, elapsedTime);
            break;
        case MenuState::OPCOES:
            renderOptionsMenu(recordsManager);
            break;
        case MenuState::FINISHED:
            renderFinishMenu(currentLap, maxLaps, elapsedTime);
            break;
        case MenuState::JOGANDO:
            // Não renderiza nada quando jogando
            break;
    }
    
    // Restaura estado OpenGL
    if (depthTestEnabled) {
        glEnable(GL_DEPTH_TEST);
    }
    if (cullEnabled) {
        glEnable(GL_CULL_FACE);
    }
    if (!blendEnabled) {
        glDisable(GL_BLEND);
    }
}

// ============================================================================
// INPUT HANDLING
// ============================================================================

bool Menu::handleInput(int key, int action, MenuState& currentState) {
    if (action != GLFW_PRESS) {
        return false;
    }
    
    // ESC fecha menu ou volta ao menu anterior
    if (key == GLFW_KEY_ESCAPE) {
        if (currentState == MenuState::PAUSE) {
            currentState = MenuState::JOGANDO;
            return true;
        } else if (currentState == MenuState::FINISHED) {
            currentState = MenuState::MENU_PRINCIPAL;
            selectedIndex = 0;
            return true;
        } else if (currentState == MenuState::OPCOES) {
            currentState = MenuState::MENU_PRINCIPAL;
            selectedIndex = 0;
            return true;
        } else if (currentState == MenuState::MENU_PRINCIPAL) {
            // Se "SAIR" está selecionado, fecha o jogo
            if (selectedIndex == 2) {
                return false; // Retorna false para indicar que deve fechar
            }
            // Se não está em SAIR, apenas retorna false (não faz nada)
            return false;
        }
        return false;
    }
    
    // Navegação com setas
    if (currentState == MenuState::FINISHED) {
        if (key == GLFW_KEY_ENTER || key == GLFW_KEY_SPACE) {
            currentState = MenuState::MENU_PRINCIPAL;
            selectedIndex = 0;
            return true;
        }
        return false;
    }
    // NOTA: Como o renderQuad inverte Y (y alto = base da tela, y baixo = topo da tela),
    // e os itens são renderizados com startY - i*spacing:
    // - i=0: y alto → aparece na BASE da tela visualmente
    // - i=1: y médio → aparece no MEIO visualmente
    // - i=2: y baixo → aparece no TOPO visualmente
    // Então UP (ir para cima visualmente) = aumentar índice (ir para item 2 que está no topo)
    // DOWN (ir para baixo visualmente) = diminuir índice (ir para item 0 que está na base)
    if (key == GLFW_KEY_UP || key == GLFW_KEY_W) {
        // Seta para cima: vai para item acima visualmente (índice maior, pois item maior está no topo)
        int maxItems = 0;
        if (currentState == MenuState::MENU_PRINCIPAL) {
            maxItems = 3;
        } else if (currentState == MenuState::PAUSE) {
            maxItems = 3; // Agora tem 3 itens: VOLTAR, REINICIAR, MENU PRINCIPAL
        } else if (currentState == MenuState::OPCOES) {
            maxItems = 1;
        }
        int oldIndex = selectedIndex;
        selectedIndex = std::min(maxItems - 1, selectedIndex + 1);
        // Toca som de navegação se mudou de item
        if (oldIndex != selectedIndex) {
            if (g_audioManager) {
                g_audioManager->playMenuNavigateSound();
            }
        }
        return true;
    }
    
    if (key == GLFW_KEY_DOWN || key == GLFW_KEY_S) {
        // Seta para baixo: vai para item abaixo visualmente (índice menor, pois item menor está na base)
        int oldIndex = selectedIndex;
        selectedIndex = std::max(0, selectedIndex - 1);
        // Toca som de navegação se mudou de item
        if (oldIndex != selectedIndex) {
            if (g_audioManager) {
                g_audioManager->playMenuNavigateSound();
            }
        }
        return true;
    }
    
    // Enter ou Space seleciona item
    if (key == GLFW_KEY_ENTER || key == GLFW_KEY_SPACE) {
        // Toca som de seleção
        if (g_audioManager) {
            g_audioManager->playMenuSelectSound();
        }
        
        if (currentState == MenuState::MENU_PRINCIPAL) {
            if (selectedIndex == 0) {
                currentState = MenuState::JOGANDO;
                selectedIndex = 0;
                return true;
            } else if (selectedIndex == 1) {
                currentState = MenuState::OPCOES;
                selectedIndex = 0;
                return true;
            } else if (selectedIndex == 2) {
                return false; // Sair
            }
        } else if (currentState == MenuState::PAUSE) {
            if (selectedIndex == 0) {
                // VOLTAR - apenas volta ao jogo, NÃO reinicia
                currentState = MenuState::JOGANDO;
                selectedIndex = 0;
                shouldResetOnResumeFlag = false; // NÃO reinicia
                std::cout << "Menu: Voltando ao jogo (sem reiniciar)" << std::endl;
                return true;
            } else if (selectedIndex == 1) {
                // REINICIAR - volta ao jogo E marca para reiniciar
                currentState = MenuState::JOGANDO;
                selectedIndex = 0;
                shouldResetOnResumeFlag = true; // MARCA para reiniciar
                std::cout << "Menu: Reiniciando jogo..." << std::endl;
                return true;
            } else if (selectedIndex == 2) {
                // MENU PRINCIPAL - volta ao menu principal
                currentState = MenuState::MENU_PRINCIPAL;
                selectedIndex = 0;
                shouldResetOnResumeFlag = false;
                std::cout << "Menu: Voltando ao menu principal" << std::endl;
                return true;
            }
        } else if (currentState == MenuState::OPCOES) {
            if (selectedIndex == 0) {
                currentState = MenuState::MENU_PRINCIPAL;
                selectedIndex = 0;
                return true;
            }
        }
    }
    
    return false;
}

// ============================================================================
// CLEANUP
// ============================================================================

void Menu::cleanup() {
    if (menuVAO != 0) {
        glDeleteVertexArrays(1, &menuVAO);
        menuVAO = 0;
    }
    if (menuVBO != 0) {
        glDeleteBuffers(1, &menuVBO);
        menuVBO = 0;
    }
    if (shaderProgram != 0) {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }
}

void Menu::setWindowSize(int width, int height) {
    windowWidth = width;
    windowHeight = height;
}

// ============================================================================
// FUNÇÕES AUXILIARES DE RENDERIZAÇÃO
// ============================================================================

void Menu::renderQuad(float x, float y, float width, float height, const glm::vec3& color) {
    renderQuad(x, y, width, height, color, 1.0f);
}

void Menu::renderQuad(float x, float y, float width, float height, 
                     const glm::vec3& color, float alpha) {
    // Passa parâmetros para o shader
    if (colorLoc >= 0) {
        glUniform3fv(colorLoc, 1, &color[0]);
    }
    if (alphaLoc >= 0) {
        glUniform1f(alphaLoc, alpha);
    }
    
    // Inverte Y para coordenadas OpenGL (0,0 está no canto inferior esquerdo)
    float yBottom = windowHeight - y - height;
    float yTop = windowHeight - y;
    
    // Cria vertices do quad em coordenadas de tela
    float vertices[] = {
        x, yBottom,        0.0f, 1.0f,  // Canto inferior esquerdo
        x + width, yBottom, 1.0f, 1.0f, // Canto inferior direito
        x + width, yTop,   1.0f, 0.0f,  // Canto superior direito
        x, yBottom,        0.0f, 1.0f,  // Repete para segundo triângulo
        x + width, yTop,   1.0f, 0.0f,
        x, yTop,           0.0f, 0.0f   // Canto superior esquerdo
    };
    
    // Upload vertices
    glBindVertexArray(menuVAO);
    glBindBuffer(GL_ARRAY_BUFFER, menuVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    
    // Renderiza
    glDrawArrays(GL_TRIANGLES, 0, 6);
    
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// Função auxiliar para calcular largura do texto
float Menu::getTextWidth(float size, const std::string& text) {
    float charWidth = size * 0.6f; // Mesmo tamanho usado em renderText
    float spacing = size * 0.1f; // Mesmo spacing usado em renderText
    float totalWidth = 0.0f;
    bool hasChars = false;
    
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        if (c == ' ' || c == '\t') {
            totalWidth += charWidth * 0.5f; // Espaços são menores
        } else {
            totalWidth += charWidth + spacing;
            hasChars = true;
        }
    }
    
    if (hasChars && totalWidth > spacing) {
        return totalWidth - spacing; // Remove o último spacing
    }
    return totalWidth;
}

void Menu::renderText(float x, float y, float size, const std::string& text, const glm::vec3& color) {
    // Renderização de texto usando padrões de letras melhorados e nítidos
    // Tamanho padronizado para todas as letras
    float charWidth = size * 0.6f; // Largura ajustada para estilo elegante
    float charHeight = size;
    float spacing = size * 0.1f;
    float lineThickness = size * 0.15f; // Espessura aumentada ligeiramente para melhor visibilidade
    
    float currentX = x;
    
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        float charX = currentX;
        float charY = y;
        
        if (c == ' ' || c == '\t') {
            currentX += charWidth * 0.5f; // Espaços são menores
            continue; // Pula espaços
        }
        
        // Converte para maiúscula se necessário
        if (c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';
        }
        
        // Renderiza letras usando padrões de linhas
        if (c >= 'A' && c <= 'Z') {
            renderLetter(charX, charY, charWidth, charHeight, lineThickness, c, color);
        } else if (c >= '0' && c <= '9') {
            renderDigit(charX, charY, charWidth, charHeight, lineThickness, c - '0', color);
        } else if (c == '(') {
            // Parêntese esquerdo - curva simplificada
            renderQuad(charX, charY + charHeight * 0.2f, lineThickness, charHeight * 0.6f, color, 1.0f);
            renderQuad(charX + lineThickness, charY + charHeight * 0.15f, lineThickness * 0.5f, lineThickness, color, 1.0f);
            renderQuad(charX + lineThickness, charY + charHeight * 0.85f - lineThickness, lineThickness * 0.5f, lineThickness, color, 1.0f);
        } else if (c == ')') {
            // Parêntese direito - curva simplificada
            renderQuad(charX + charWidth - lineThickness, charY + charHeight * 0.2f, lineThickness, charHeight * 0.6f, color, 1.0f);
            renderQuad(charX + charWidth - lineThickness * 1.5f, charY + charHeight * 0.15f, lineThickness * 0.5f, lineThickness, color, 1.0f);
            renderQuad(charX + charWidth - lineThickness * 1.5f, charY + charHeight * 0.85f - lineThickness, lineThickness * 0.5f, lineThickness, color, 1.0f);
        } else if (c == '&') {
            // Símbolo "&" (E comercial)
            // Parte superior curva
            renderQuad(charX + charWidth * 0.3f, charY, charWidth * 0.4f, lineThickness, color, 1.0f);
            // Linha esquerda
            renderQuad(charX, charY + charHeight * 0.3f, lineThickness, charHeight * 0.4f, color, 1.0f);
            // Linha direita superior
            renderQuad(charX + charWidth - lineThickness, charY + charHeight * 0.2f, lineThickness, charHeight * 0.3f, color, 1.0f);
            // Linha horizontal do meio
            renderQuad(charX + charWidth * 0.2f, charY + charHeight * 0.5f, charWidth * 0.6f, lineThickness, color, 1.0f);
            // Linha direita inferior
            renderQuad(charX + charWidth - lineThickness, charY + charHeight * 0.6f, lineThickness, charHeight * 0.3f, color, 1.0f);
            // Linha esquerda inferior
            renderQuad(charX, charY + charHeight * 0.7f, lineThickness, charHeight * 0.3f, color, 1.0f);
            // Base curva
            renderQuad(charX + charWidth * 0.2f, charY + charHeight - lineThickness, charWidth * 0.6f, lineThickness, color, 1.0f);
        } else if (c == '-' && i + 1 < text.length() && text[i + 1] == '>') {
            // Seta "->" (dois caracteres)
            // Linha horizontal
            renderQuad(charX, charY + charHeight * 0.5f - lineThickness/2, charWidth * 0.6f, lineThickness, color, 1.0f);
            // Ponta da seta (triângulo)
            float arrowX = charX + charWidth * 0.6f;
            float arrowY = charY + charHeight * 0.5f;
            float arrowSize = charWidth * 0.4f;
            // Triângulo da seta usando quads
            int arrowSteps = static_cast<int>(arrowSize / lineThickness) + 1;
            for (int j = 0; j < arrowSteps; ++j) {
                float progress = static_cast<float>(j) / static_cast<float>(arrowSteps);
                float arrowWidth = (arrowSize - progress * arrowSize) * 0.5f;
                renderQuad(arrowX + progress * arrowSize, arrowY - arrowWidth/2, lineThickness, arrowWidth, color, 1.0f);
            }
            // Pula o próximo caractere '>'
            i++;
            currentX += charWidth + spacing;
            continue;
        } else {
            // Outros caracteres: quad simples
            renderQuad(charX, charY, charWidth * 0.8f, charHeight * 0.8f, color, 0.7f);
        }
        
        currentX += charWidth + spacing;
    }
}

void Menu::renderLetter(float x, float y, float width, float height, float lineThickness, char letter, const glm::vec3& color) {
    // Padrões melhorados para letras maiúsculas (mais legíveis)
    // NOTA: renderQuad já inverte Y, então y=0 está no topo da janela
    // Mas aqui y é passado como coordenada de janela (topo=0), então precisamos inverter
    float t = lineThickness;
    float w = width;
    float h = height;
    float gap = t * 0.4f; // Gap ajustado para melhor visibilidade das letras
    
    // Como renderQuad inverte Y, precisamos pensar ao contrário:
    // Se queremos renderizar no topo da letra (y), renderQuad vai colocar no bottom
    // Então: topo da letra = y, base da letra = y + h
    // Mas renderQuad inverte, então: renderQuad(x, y, w, h) coloca no topo da janela
    
    switch (letter) {
        case 'A':
            // Topo da letra (fino e elegante)
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f);
            // Esquerda (começa um pouco abaixo do topo)
            renderQuad(x, y + h * 0.2f, t, h * 0.8f, color, 1.0f);
            // Direita
            renderQuad(x + w - t, y + h * 0.2f, t, h * 0.8f, color, 1.0f);
            // Meio (fino e elegante)
            renderQuad(x + gap, y + h/2 - t/2, w - 2*gap, t, color, 1.0f);
            break;
        case 'B':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y, w - gap - t, t, color, 1.0f); // Topo (fino)
            renderQuad(x + gap, y + h/2 - t/2, w - gap - t, t, color, 1.0f); // Meio (fino)
            renderQuad(x + gap, y + h - t, w - gap - t, t, color, 1.0f); // Base (fino)
            renderQuad(x + w - t, y, t, h/2 - gap, color, 1.0f); // Direita topo (fino)
            renderQuad(x + w - t, y + h/2 + gap, t, h/2 - gap, color, 1.0f); // Direita base (fino)
            break;
        case 'C':
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x, y + gap, t, h - 2*gap, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f); // Base (fino)
            break;
        case 'F':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino) - vertical completa
            renderQuad(x + gap, y, w - gap, t, color, 1.0f); // Topo (fino) - horizontal completa
            renderQuad(x + gap, y + h/2 - t/2, w * 0.75f - gap, t, color, 1.0f); // Meio (fino) - horizontal parcial
            break;
        case 'D':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y, w - gap - t, t, color, 1.0f); // Topo (fino)
            renderQuad(x + gap, y + h - t, w - gap - t, t, color, 1.0f); // Base (fino)
            renderQuad(x + w - t, y + gap, t, h - 2*gap, color, 1.0f); // Direita (fino)
            break;
        case 'E':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y, w - gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x + gap, y + h/2 - t/2, w * 0.7f - gap, t, color, 1.0f); // Meio (fino)
            renderQuad(x + gap, y + h - t, w - gap, t, color, 1.0f); // Base (fino)
            break;
        case 'G':
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x, y + gap, t, h - 2*gap, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f); // Base (fino)
            renderQuad(x + w - t, y + h/2 + gap, t, h/2 - gap, color, 1.0f); // Direita base (fino)
            renderQuad(x + w/2, y + h/2 - t/2, w/2 - gap, t, color, 1.0f); // Meio direito (fino)
            break;
        case 'I':
            renderQuad(x + w/2 - t/2, y, t, h, color, 1.0f); // Centro (fino)
            renderQuad(x, y, w, t, color, 1.0f); // Topo (fino)
            renderQuad(x, y + h - t, w, t, color, 1.0f); // Base (fino)
            break;
        case 'J':
            renderQuad(x + w/2 - t/2, y + gap, t, h * 0.8f - gap, color, 1.0f); // Centro (fino)
            renderQuad(x, y, w, t, color, 1.0f); // Topo (fino)
            renderQuad(x, y + h - t, w * 0.65f, t, color, 1.0f); // Base (fino)
            break;
        case 'L':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y + h - t, w - gap, t, color, 1.0f); // Base (fino)
            break;
        case 'M':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + w - t, y, t, h, color, 1.0f); // Direita (fino)
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x + w/2 - t/2, y, t, h * 0.65f, color, 1.0f); // Centro (fino)
            break;
        case 'N': {
            // N - duas verticais e uma diagonal conectando-as
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + w - t, y, t, h, color, 1.0f); // Direita (fino)
            // Diagonal melhorada: vai do topo esquerdo ao fundo direito
            // Usa múltiplos quads pequenos para criar uma diagonal mais suave
            int diagonalSteps = 8;
            for (int i = 0; i < diagonalSteps; ++i) {
                float progress = static_cast<float>(i) / static_cast<float>(diagonalSteps);
                float diagX = x + progress * (w - t);
                float diagY = y + progress * h;
                float diagHeight = h / static_cast<float>(diagonalSteps);
                renderQuad(diagX, diagY, t, diagHeight + t, color, 1.0f);
            }
            break;
        }
        case 'O':
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x, y + gap, t, h - 2*gap, color, 1.0f); // Esquerda (fino)
            renderQuad(x + w - t, y + gap, t, h - 2*gap, color, 1.0f); // Direita (fino)
            renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f); // Base (fino)
            break;
        case 'R':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y, w - gap - t, t, color, 1.0f); // Topo (fino)
            renderQuad(x + gap, y + h/2 - t/2, w - gap - t, t, color, 1.0f); // Meio (fino)
            renderQuad(x + w - t, y, t, h/2 - gap, color, 1.0f); // Direita topo (fino)
            renderQuad(x + w/2, y + h/2 + gap, t, h/2 - gap, color, 1.0f); // Diagonal (fino)
            break;
        case 'S':
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x + gap, y + h/2 - t/2, w - 2*gap, t, color, 1.0f); // Meio (fino)
            renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f); // Base (fino)
            renderQuad(x, y, t, h/2 - gap, color, 1.0f); // Esquerda topo (fino)
            renderQuad(x + w - t, y + h/2 + gap, t, h/2 - gap, color, 1.0f); // Direita base (fino)
            break;
        case 'T':
            renderQuad(x, y, w, t, color, 1.0f); // Topo (fino)
            renderQuad(x + w/2 - t/2, y, t, h, color, 1.0f); // Centro (fino)
            break;
        case 'U':
            renderQuad(x, y + gap, t, h - gap, color, 1.0f); // Esquerda (fino)
            renderQuad(x + w - t, y + gap, t, h - gap, color, 1.0f); // Direita (fino)
            renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f); // Base (fino)
            break;
        case 'V': {
            // V melhorada - duas linhas diagonais que se encontram na base
            float vTopOffset = h * 0.15f;
            float vBottomWidth = t * 1.5f;
            // Linha esquerda diagonal
            float leftStartX = x;
            float leftStartY = y + vTopOffset;
            float leftEndX = x + w/2 - vBottomWidth/2;
            float leftEndY = y + h;
            float leftLength = sqrtf((leftEndX - leftStartX) * (leftEndX - leftStartX) + (leftEndY - leftStartY) * (leftEndY - leftStartY));
            int leftSteps = static_cast<int>(leftLength / t) + 1;
            for (int i = 0; i < leftSteps; ++i) {
                float progress = static_cast<float>(i) / static_cast<float>(leftSteps);
                float px = leftStartX + progress * (leftEndX - leftStartX);
                float py = leftStartY + progress * (leftEndY - leftStartY);
                renderQuad(px, py, t, t * 1.2f, color, 1.0f);
            }
            // Linha direita diagonal
            float rightStartX = x + w - t;
            float rightStartY = y + vTopOffset;
            float rightEndX = x + w/2 + vBottomWidth/2;
            float rightEndY = y + h;
            float rightLength = sqrtf((rightEndX - rightStartX) * (rightEndX - rightStartX) + (rightEndY - rightStartY) * (rightEndY - rightStartY));
            int rightSteps = static_cast<int>(rightLength / t) + 1;
            for (int i = 0; i < rightSteps; ++i) {
                float progress = static_cast<float>(i) / static_cast<float>(rightSteps);
                float px = rightStartX + progress * (rightEndX - rightStartX);
                float py = rightStartY + progress * (rightEndY - rightStartY);
                renderQuad(px, py, t, t * 1.2f, color, 1.0f);
            }
            break;
        }
        case 'P':
            renderQuad(x, y, t, h, color, 1.0f); // Esquerda (fino)
            renderQuad(x + gap, y, w - gap - t, t, color, 1.0f); // Topo (fino)
            renderQuad(x + gap, y + h/2 - t/2, w - gap - t, t, color, 1.0f); // Meio (fino)
            renderQuad(x + w - t, y, t, h/2 - gap, color, 1.0f); // Direita topo (fino)
            break;
        case 'Q':
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x, y + gap, t, h - 2*gap, color, 1.0f); // Esquerda (fino)
            renderQuad(x + w - t, y + gap, t, h * 0.7f, color, 1.0f); // Direita (fino)
            renderQuad(x + gap, y + h - t, w * 0.8f, t, color, 1.0f); // Base (fino)
            renderQuad(x + w * 0.7f, y + h * 0.7f, t, h * 0.3f, color, 1.0f); // Cauda (fino)
            break;
        case 'W':
            renderQuad(x, y + h * 0.2f, t, h * 0.8f, color, 1.0f); // Esquerda (fino)
            renderQuad(x + w - t, y + h * 0.2f, t, h * 0.8f, color, 1.0f); // Direita (fino)
            renderQuad(x + w/2 - t/2, y + h * 0.2f, t, h * 0.6f, color, 1.0f); // Centro (fino)
            renderQuad(x + w/4 - t/2, y + h - t, t, h * 0.2f, color, 1.0f); // Base esquerda (fino)
            renderQuad(x + 3*w/4 - t/2, y + h - t, t, h * 0.2f, color, 1.0f); // Base direita (fino)
            break;
        case 'X':
            // X - duas diagonais (finas e elegantes)
            renderQuad(x, y, t, h * 0.5f, color, 1.0f); // Diagonal esquerda topo
            renderQuad(x + w - t, y, t, h * 0.5f, color, 1.0f); // Diagonal direita topo
            renderQuad(x, y + h * 0.5f, t, h * 0.5f, color, 1.0f); // Diagonal esquerda base
            renderQuad(x + w - t, y + h * 0.5f, t, h * 0.5f, color, 1.0f); // Diagonal direita base
            break;
        case 'Y':
            renderQuad(x + w/2 - t/2, y, t, h * 0.6f, color, 1.0f); // Centro topo (fino)
            renderQuad(x, y + h * 0.6f, t, h * 0.4f, color, 1.0f); // Esquerda base (fino)
            renderQuad(x + w - t, y + h * 0.6f, t, h * 0.4f, color, 1.0f); // Direita base (fino)
            break;
        case 'Z':
            renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f); // Topo (fino)
            renderQuad(x + w * 0.7f, y + h * 0.4f, t, h * 0.2f, color, 1.0f); // Diagonal (fino)
            renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f); // Base (fino)
            break;
        default:
            // Outras letras: renderiza como quad simples mas visível
            renderQuad(x + w * 0.1f, y + h * 0.1f, w * 0.8f, h * 0.8f, color, 0.8f);
            break;
    }
}

void Menu::renderDigit(float x, float y, float width, float height, float lineWidth, int digit, const glm::vec3& color) {
    // Display 7-segmentos para renderizar números legíveis e nítidos
    if (digit < 0 || digit > 9) return;
    
    float w = width;
    float h = height;
    float t = lineWidth; // Espessura fina e elegante
    float gap = t * 0.5f; // Gap para estilo elegante
    
    // Define quais segmentos devem ser ligados para cada dígito (7-segmentos)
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
    
    // NOTA: y está no topo da letra (coordenada de janela), renderQuad inverte Y
    // Segmento a (topo) - renderiza no topo (y) - fino e elegante
    if (seg[0]) {
        renderQuad(x + gap, y, w - 2*gap, t, color, 1.0f);
    }
    // Segmento d (base) - renderiza na base (y + h - t) - fino e elegante
    if (seg[3]) {
        renderQuad(x + gap, y + h - t, w - 2*gap, t, color, 1.0f);
    }
    // Segmento b (top-right) - parte superior direita - fino
    if (seg[1]) {
        renderQuad(x + w - t, y + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento c (bottom-right) - parte inferior direita - fino
    if (seg[2]) {
        renderQuad(x + w - t, y + h/2 + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento f (top-left) - parte superior esquerda - fino
    if (seg[5]) {
        renderQuad(x, y + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento e (bottom-left) - parte inferior esquerda - fino
    if (seg[4]) {
        renderQuad(x, y + h/2 + gap, t, h/2 - 2*gap, color, 1.0f);
    }
    // Segmento g (middle) - meio do dígito - fino e elegante
    if (seg[6]) {
        renderQuad(x + gap, y + h/2 - t/2, w - 2*gap, t, color, 1.0f);
    }
}

void Menu::renderNumber(float x, float y, float size, int number, const glm::vec3& color) {
    std::string numStr = std::to_string(number);
    float charWidth = size * 0.6f;
    float spacing = size * 0.1f;
    
    for (size_t i = 0; i < numStr.length(); ++i) {
        int digit = numStr[i] - '0';
        float charX = x + i * (charWidth + spacing);
        renderDigit(charX, y, charWidth, size, size * 0.1f, digit, color);
    }
}

void Menu::renderTime(float x, float y, float size, float time, const glm::vec3& color) {
    // Versão simplificada
    std::stringstream ss;
    ss << std::fixed << std::setprecision(1) << time << "s";
    renderText(x, y, size, ss.str(), color);
}

// ============================================================================
// RENDERIZAÇÃO DE MENUS ESPECÍFICOS
// ============================================================================

void Menu::renderMainMenu() {
    float centerX = windowWidth / 2.0f;
    float centerY = windowHeight / 2.0f;
    
    float panelX = centerX - MENU_PANEL_WIDTH / 2.0f;
    float panelY = centerY - MENU_PANEL_HEIGHT / 2.0f;
    
    // Paleta de cores moderna e atraente
    glm::vec3 bgDark(0.02f, 0.04f, 0.08f); // Azul escuro profundo
    glm::vec3 bgGradient1(0.05f, 0.1f, 0.15f); // Gradiente 1
    glm::vec3 bgGradient2(0.08f, 0.12f, 0.2f); // Gradiente 2
    glm::vec3 panelColor(0.1f, 0.15f, 0.22f); // Azul escuro mais rico
    glm::vec3 panelGradient(0.12f, 0.18f, 0.28f); // Gradiente do painel
    glm::vec3 accentCyan(0.3f, 0.9f, 1.0f); // Ciano brilhante (principal)
    glm::vec3 accentOrange(1.0f, 0.7f, 0.3f); // Laranja (destaques)
    glm::vec3 accentPurple(0.8f, 0.5f, 1.0f); // Roxo (secundário)
    glm::vec3 textNormal(0.7f, 0.9f, 1.0f); // Azul claro para texto
    glm::vec3 textDim(0.5f, 0.7f, 0.9f); // Azul médio para texto secundário
    
    // Fundo com gradiente elegante (simulado com múltiplos quads)
    renderQuad(0, 0, windowWidth, windowHeight, bgDark, 1.0f); // Base
    renderQuad(0, 0, windowWidth, windowHeight * 0.5f, bgGradient1, 0.6f); // Topo
    renderQuad(0, windowHeight * 0.5f, windowWidth, windowHeight * 0.5f, bgGradient2, 0.4f); // Base
    // Padrão de grade sutil
    float gridSize = 80.0f;
    for (float gx = 0; gx < windowWidth; gx += gridSize) {
        renderQuad(gx, 0, 1.0f, windowHeight, accentCyan, 0.05f);
    }
    for (float gy = 0; gy < windowHeight; gy += gridSize) {
        renderQuad(0, gy, windowWidth, 1.0f, accentCyan, 0.05f);
    }
    
    // Sombra do painel (efeito de profundidade)
    float shadowOffset = 10.0f;
    renderQuad(panelX + shadowOffset, panelY - shadowOffset, 
               MENU_PANEL_WIDTH, MENU_PANEL_HEIGHT, 
               glm::vec3(0.0f, 0.0f, 0.0f), 0.6f);
    
    // Painel do menu com gradiente (azul escuro elegante)
    renderQuad(panelX, panelY, MENU_PANEL_WIDTH, MENU_PANEL_HEIGHT, 
               panelColor, 0.98f); // Base
    renderQuad(panelX, panelY, MENU_PANEL_WIDTH, MENU_PANEL_HEIGHT * 0.3f, 
               panelGradient, 0.5f); // Gradiente no topo
    
    // Borda externa brilhante (ciano)
    float outerBorder = 6.0f;
    renderQuad(panelX - outerBorder, panelY - outerBorder, 
               MENU_PANEL_WIDTH + 2*outerBorder, outerBorder, 
               accentCyan, 1.0f); // Topo
    renderQuad(panelX - outerBorder, panelY + MENU_PANEL_HEIGHT, 
               MENU_PANEL_WIDTH + 2*outerBorder, outerBorder, 
               accentCyan, 1.0f); // Base
    renderQuad(panelX - outerBorder, panelY, 
               outerBorder, MENU_PANEL_HEIGHT, 
               accentCyan, 1.0f); // Esquerda
    renderQuad(panelX + MENU_PANEL_WIDTH, panelY, 
               outerBorder, MENU_PANEL_HEIGHT, 
               accentCyan, 1.0f); // Direita
    
    // Borda interna sutil (laranja)
    float innerBorder = 2.0f;
    renderQuad(panelX, panelY + MENU_PANEL_HEIGHT - innerBorder, 
               MENU_PANEL_WIDTH, innerBorder, 
               accentOrange, 0.7f);
    
    // Título "CAR RACING 3D" (texto real com cores vibrantes - CENTRALIZADO)
    float titleY = panelY + MENU_PANEL_HEIGHT - 90.0f;
    float titleWidth = getTextWidth(MENU_TITLE_SIZE, "CAR RACING 3D");
    float titleX = centerX - titleWidth / 2.0f;
    renderText(titleX, titleY, MENU_TITLE_SIZE, "CAR RACING 3D", accentCyan);
    
    // Linha decorativa abaixo do título (gradiente ciano-laranja)
    float lineY = titleY - 25.0f;
    renderQuad(panelX + 50.0f, lineY, MENU_PANEL_WIDTH - 100.0f, 3.0f, accentCyan, 0.9f);
    renderQuad(panelX + 50.0f, lineY - 2.0f, (MENU_PANEL_WIDTH - 100.0f) * 0.6f, 2.0f, accentOrange, 0.6f);
    
    // Itens do menu
    std::vector<std::string> items = {"INICIAR", "INFORMACOES", "SAIR"};
    float startY = panelY + MENU_PANEL_HEIGHT - 220.0f;
    
    for (size_t i = 0; i < items.size(); ++i) {
        float itemY = startY - i * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING);
        
        // Calcula largura do texto para centralizar
        float textWidth = getTextWidth(MENU_TEXT_SIZE, items[i]);
        float itemX = centerX - textWidth / 2.0f;
        float itemBoxWidth = std::max(280.0f, textWidth + 140.0f); // Largura maior para evitar sobreposição
        float textPadding = 25.0f; // Padding para garantir que texto não toca nas bordas
        
        // Fundo do item selecionado (destaque elegante com efeitos)
        if (static_cast<int>(i) == selectedIndex) {
            // Sombra externa grande
            renderQuad(centerX - itemBoxWidth/2.0f + 6.0f, itemY - 6.0f, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.0f, 0.0f, 0.0f), 0.6f);
            // Sombra interna
            renderQuad(centerX - itemBoxWidth/2.0f + 3.0f, itemY - 3.0f, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.0f, 0.0f, 0.0f), 0.4f);
            // Fundo principal com gradiente
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.2f, 0.35f, 0.5f), 0.9f); // Base
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT * 0.4f, 
                       glm::vec3(0.25f, 0.45f, 0.65f), 0.6f); // Gradiente topo
            // Brilho superior
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, 3.0f, accentCyan, 0.8f);
            // Borda brilhante (ciano neon)
            float borderThick = 3.0f;
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, borderThick, accentCyan, 1.0f); // Topo
            renderQuad(centerX - itemBoxWidth/2.0f, itemY + MENU_ITEM_HEIGHT - borderThick, itemBoxWidth, borderThick, accentCyan, 1.0f); // Base
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, borderThick, MENU_ITEM_HEIGHT, accentCyan, 0.8f); // Esquerda
            renderQuad(centerX + itemBoxWidth/2.0f - borderThick, itemY, borderThick, MENU_ITEM_HEIGHT, accentCyan, 0.8f); // Direita
            // Seta indicadora brilhante (laranja)
            renderQuad(centerX - itemBoxWidth/2.0f - 25.0f, itemY + MENU_ITEM_HEIGHT/2 - 10.0f, 
                       20.0f, 20.0f, accentOrange, 1.0f);
            // Brilho na seta
            renderQuad(centerX - itemBoxWidth/2.0f - 22.0f, itemY + MENU_ITEM_HEIGHT/2 - 7.0f, 
                       14.0f, 14.0f, glm::vec3(1.0f, 0.9f, 0.6f), 0.7f);
        } else {
            // Efeito sutil para itens não selecionados
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.1f, 0.15f, 0.22f), 0.3f);
        }
        
        // Texto do item (texto real - CENTRALIZADO com padding para não tocar nas bordas)
        glm::vec3 textColor = (static_cast<int>(i) == selectedIndex) ? 
            accentCyan : textNormal;
        // Garante que o texto não toca nas bordas do quadrado
        itemX = std::max(centerX - itemBoxWidth/2.0f + textPadding, 
                        std::min(itemX, centerX + itemBoxWidth/2.0f - textPadding - textWidth));
        renderText(itemX, itemY + MENU_ITEM_HEIGHT/2 - MENU_TEXT_SIZE/2, 
                   MENU_TEXT_SIZE, items[i], textColor);
    }
    
    // Instruções removidas conforme solicitado
}

void Menu::renderPauseMenu(int currentLap, int maxLaps, float elapsedTime) {
    (void)currentLap; (void)maxLaps; (void)elapsedTime;
    
    float centerX = windowWidth / 2.0f;
    float centerY = windowHeight / 2.0f;
    
    float pausePanelWidth = 350.0f;
    float pausePanelHeight = 200.0f;
    float panelX = centerX - pausePanelWidth / 2.0f;
    float panelY = centerY - pausePanelHeight / 2.0f;
    
    // Paleta de cores
    glm::vec3 bgDark(0.0f, 0.0f, 0.0f);
    glm::vec3 bgGradient1(0.05f, 0.1f, 0.15f);
    glm::vec3 panelColor(0.1f, 0.15f, 0.22f);
    glm::vec3 panelGradient(0.12f, 0.18f, 0.28f);
    glm::vec3 accentCyan(0.3f, 0.9f, 1.0f);
    glm::vec3 accentOrange(1.0f, 0.7f, 0.3f);
    glm::vec3 textNormal(0.7f, 0.9f, 1.0f);
    
    // Fundo ESCURO que cobre toda a tela (para esconder a pista parada)
    renderQuad(0, 0, windowWidth, windowHeight, bgDark, 0.85f); // Overlay escuro principal
    renderQuad(0, 0, windowWidth, windowHeight, glm::vec3(0.0f, 0.0f, 0.0f), 0.7f); // Camada adicional para garantir que a pista não aparece
    
    // Sombra do painel
    float shadowOffset = 8.0f;
    renderQuad(panelX + shadowOffset, panelY - shadowOffset, 
               pausePanelWidth, pausePanelHeight, 
               bgDark, 0.5f);
    
    // Painel do menu com gradiente (azul escuro)
    renderQuad(panelX, panelY, pausePanelWidth, pausePanelHeight, 
               panelColor, 0.98f);
    renderQuad(panelX, panelY, pausePanelWidth, pausePanelHeight * 0.3f, 
               panelGradient, 0.5f);
    
    // Borda do painel (ciano)
    float borderWidth = 4.0f;
    renderQuad(panelX - borderWidth, panelY - borderWidth, 
               pausePanelWidth + 2*borderWidth, borderWidth, 
               accentCyan, 1.0f);
    renderQuad(panelX - borderWidth, panelY + pausePanelHeight, 
               pausePanelWidth + 2*borderWidth, borderWidth, 
               accentCyan, 1.0f);
    renderQuad(panelX - borderWidth, panelY, 
               borderWidth, pausePanelHeight, 
               accentCyan, 1.0f);
    renderQuad(panelX + pausePanelWidth, panelY, 
               borderWidth, pausePanelHeight, 
               accentCyan, 1.0f);
    
    // Título "PAUSADO" (texto real - laranja)
    float titleY = panelY + pausePanelHeight - 50.0f;
    float titleX = centerX - 100.0f;
    renderText(titleX, titleY, MENU_TEXT_SIZE * 0.9f, "PAUSADO", accentOrange);
    
    // Linha decorativa (ciano)
    renderQuad(panelX + 30.0f, titleY - 18.0f, pausePanelWidth - 60.0f, 2.0f, accentCyan, 0.8f);
    
    // Itens do menu
    std::vector<std::string> items = {"VOLTAR (P)", "REINICIAR (R)", "MENU PRINCIPAL"};
    float startY = panelY + pausePanelHeight - 100.0f;
    float itemSpacing = 55.0f;
    
    for (size_t i = 0; i < items.size(); ++i) {
        float itemY = startY - i * itemSpacing;
        
        // Calcula largura do texto para centralizar
        float textWidth = getTextWidth(MENU_TEXT_SIZE * 0.7f, items[i]);
        float itemX = centerX - textWidth / 2.0f;
        float itemBoxWidth = std::max(240.0f, textWidth + 120.0f);
        
        // Fundo do item selecionado (com efeitos melhorados)
        if (static_cast<int>(i) == selectedIndex) {
            renderQuad(centerX - itemBoxWidth/2.0f + 6.0f, itemY - 6.0f, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       bgDark, 0.6f); // Sombra externa
            renderQuad(centerX - itemBoxWidth/2.0f + 3.0f, itemY - 3.0f, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       bgDark, 0.4f); // Sombra interna
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.2f, 0.35f, 0.5f), 0.9f); // Fundo
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT * 0.4f, 
                       glm::vec3(0.25f, 0.45f, 0.65f), 0.6f); // Gradiente
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, 3.0f, accentCyan, 0.8f); // Brilho
            float borderThick = 3.0f;
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, borderThick, accentCyan, 1.0f); // Borda topo
            renderQuad(centerX - itemBoxWidth/2.0f, itemY + MENU_ITEM_HEIGHT - borderThick, itemBoxWidth, borderThick, accentCyan, 1.0f); // Borda base
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, borderThick, MENU_ITEM_HEIGHT, accentCyan, 0.8f); // Esquerda
            renderQuad(centerX + itemBoxWidth/2.0f - borderThick, itemY, borderThick, MENU_ITEM_HEIGHT, accentCyan, 0.8f); // Direita
            // Seta (laranja brilhante)
            renderQuad(centerX - itemBoxWidth/2.0f - 20.0f, itemY + MENU_ITEM_HEIGHT/2 - 10.0f, 
                       20.0f, 20.0f, accentOrange, 1.0f);
            renderQuad(centerX - itemBoxWidth/2.0f - 17.0f, itemY + MENU_ITEM_HEIGHT/2 - 7.0f, 
                       14.0f, 14.0f, glm::vec3(1.0f, 0.9f, 0.6f), 0.7f); // Brilho na seta
        } else {
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.1f, 0.15f, 0.22f), 0.3f);
        }
        
        // Texto do item (texto real - CENTRALIZADO)
        glm::vec3 textColor = (static_cast<int>(i) == selectedIndex) ? 
            accentCyan : textNormal;
        renderText(itemX, itemY + MENU_ITEM_HEIGHT/2 - MENU_TEXT_SIZE*0.7f/2, 
                   MENU_TEXT_SIZE * 0.7f, items[i], textColor);
    }
}

void Menu::renderFinishMenu(int currentLap, int maxLaps, float elapsedTime) {
    float centerX = windowWidth / 2.0f;
    float centerY = windowHeight / 2.0f;
    float panelWidth = 520.0f;
    float panelHeight = 260.0f;
    float panelX = centerX - panelWidth / 2.0f;
    float panelY = centerY - panelHeight / 2.0f;

    glm::vec3 bgDark(0.02f, 0.04f, 0.08f);
    glm::vec3 panelColor(0.1f, 0.15f, 0.22f);
    glm::vec3 accentCyan(0.3f, 0.9f, 1.0f);
    glm::vec3 accentGreen(0.2f, 0.9f, 0.5f);
    glm::vec3 textNormal(0.8f, 0.9f, 1.0f);

    // Fundo escurecido
    renderQuad(0, 0, windowWidth, windowHeight, bgDark, 0.85f);

    // Painel
    renderQuad(panelX, panelY, panelWidth, panelHeight, panelColor, 0.98f);
    renderQuad(panelX, panelY + panelHeight - 3.0f, panelWidth, 3.0f, accentCyan, 0.9f);

    // Título
    std::string title = "PARABENS!";
    float titleSize = 44.0f;
    float titleX = centerX - getTextWidth(titleSize, title) / 2.0f;
    renderText(titleX, panelY + panelHeight - 70.0f, titleSize, title, accentGreen);

    // Texto de conclusão
    std::string line1 = "Completaste todas as " + std::to_string(maxLaps) + " voltas";
    float line1Size = 24.0f;
    float line1X = centerX - getTextWidth(line1Size, line1) / 2.0f;
    renderText(line1X, panelY + panelHeight - 120.0f, line1Size, line1, textNormal);

    std::stringstream tt;
    tt << "Tempo total: " << std::fixed << std::setprecision(1) << elapsedTime << "s";
    std::string line2 = tt.str();
    float line2Size = 24.0f;
    float line2X = centerX - getTextWidth(line2Size, line2) / 2.0f;
    renderText(line2X, panelY + panelHeight - 160.0f, line2Size, line2, textNormal);

    std::string hint = "ENTER para voltar ao menu";
    float hintSize = 20.0f;
    float hintX = centerX - getTextWidth(hintSize, hint) / 2.0f;
    renderText(hintX, panelY + 30.0f, hintSize, hint, accentCyan);
}

void Menu::renderOptionsMenu(void* recordsManager) {
    float centerX = windowWidth / 2.0f;
    float centerY = windowHeight / 2.0f;
    
    // Paleta de cores
    glm::vec3 bgDark(0.02f, 0.04f, 0.08f);
    glm::vec3 bgGradient1(0.05f, 0.1f, 0.15f);
    glm::vec3 bgGradient2(0.08f, 0.12f, 0.2f);
    glm::vec3 panelColor(0.1f, 0.15f, 0.22f);
    glm::vec3 panelGradient(0.12f, 0.18f, 0.28f);
    glm::vec3 accentCyan(0.3f, 0.9f, 1.0f);
    glm::vec3 accentPurple(0.8f, 0.5f, 1.0f);
    glm::vec3 accentOrange(1.0f, 0.7f, 0.3f);
    glm::vec3 textNormal(0.7f, 0.9f, 1.0f);
    glm::vec3 textDim(0.5f, 0.7f, 0.9f);
    
    // Fundo escuro semi-transparente com gradiente
    renderQuad(0, 0, windowWidth, windowHeight, bgDark, 0.95f);
    renderQuad(0, 0, windowWidth, windowHeight * 0.5f, bgGradient1, 0.5f);
    renderQuad(0, windowHeight * 0.5f, windowWidth, windowHeight * 0.5f, bgGradient2, 0.3f);
    
    // Título "INFORMACOES" (texto real - roxo - CENTRALIZADO no topo)
    float titleY = 80.0f;
    float titleWidth = getTextWidth(MENU_TITLE_SIZE, "INFORMACOES");
    float titleX = centerX - titleWidth / 2.0f;
    renderText(titleX, titleY, MENU_TITLE_SIZE, "INFORMACOES", accentPurple);
    
    // Linha decorativa abaixo do título
    renderQuad(centerX - 200.0f, titleY - 25.0f, 400.0f, 3.0f, accentPurple, 0.8f);
    
    // ========================================================================
    // PAINEL 1: REGRAS DO JOGO (lado esquerdo)
    // ========================================================================
    float panel1Width = 500.0f;
    float panel1Height = 450.0f;
    float panel1X = centerX - panel1Width - 30.0f;
    float panel1Y = centerY - panel1Height / 2.0f + 40.0f;
    
    // Sombra do painel 1 (melhorada com múltiplas camadas)
    float shadowOffset = 10.0f;
    renderQuad(panel1X + shadowOffset, panel1Y - shadowOffset, 
               panel1Width, panel1Height, 
               glm::vec3(0.0f, 0.0f, 0.0f), 0.7f); // Sombra externa
    renderQuad(panel1X + shadowOffset * 0.5f, panel1Y - shadowOffset * 0.5f, 
               panel1Width, panel1Height, 
               glm::vec3(0.0f, 0.0f, 0.0f), 0.4f); // Sombra interna
    
    // Painel 1 com gradiente melhorado
    renderQuad(panel1X, panel1Y, panel1Width, panel1Height, 
               panelColor, 0.98f);
    renderQuad(panel1X, panel1Y, panel1Width, panel1Height * 0.3f, 
               panelGradient, 0.6f); // Gradiente mais visível
    
    // Borda externa brilhante melhorada (ciano com brilho)
    float outerBorder = 6.0f;
    // Borda externa com brilho
    renderQuad(panel1X - outerBorder, panel1Y - outerBorder, 
               panel1Width + 2*outerBorder, outerBorder, 
               accentCyan, 1.0f);
    renderQuad(panel1X - outerBorder, panel1Y + panel1Height, 
               panel1Width + 2*outerBorder, outerBorder, 
               accentCyan, 1.0f);
    renderQuad(panel1X - outerBorder, panel1Y, 
               outerBorder, panel1Height, 
               accentCyan, 1.0f);
    renderQuad(panel1X + panel1Width, panel1Y, 
               outerBorder, panel1Height, 
               accentCyan, 1.0f);
    // Brilho interno nas bordas
    float innerGlow = 2.0f;
    renderQuad(panel1X - outerBorder + innerGlow, panel1Y - outerBorder + innerGlow, 
               panel1Width + 2*(outerBorder - innerGlow), innerGlow, 
               glm::vec3(0.5f, 0.95f, 1.0f), 0.6f);
    renderQuad(panel1X - outerBorder + innerGlow, panel1Y + panel1Height - innerGlow, 
               panel1Width + 2*(outerBorder - innerGlow), innerGlow, 
               glm::vec3(0.5f, 0.95f, 1.0f), 0.6f);
    renderQuad(panel1X - outerBorder + innerGlow, panel1Y, 
               innerGlow, panel1Height, 
               glm::vec3(0.5f, 0.95f, 1.0f), 0.6f);
    renderQuad(panel1X + panel1Width - innerGlow, panel1Y, 
               innerGlow, panel1Height, 
               glm::vec3(0.5f, 0.95f, 1.0f), 0.6f);
    
    // Texto das regras (com padding para não tocar nas bordas) - título removido
    float rulesTextY = panel1Y + panel1Height - 50.0f;
    float rulesTextSize = MENU_TEXT_SIZE * 0.45f; // Tamanho aumentado para melhor legibilidade
    float rulesLineSpacing = 50.0f; // Espaçamento aumentado entre regras
    float rulesPadding = 40.0f; // Padding para não tocar nas bordas
    
    std::vector<std::string> rules = {
        "COMPLETA 3 VOLTAS NA PISTA",
        "EVITA OS OBSTACULOS",
        "NAO SAIR DA PISTA",
        "COMPLETA O MAIS RAPIDO",
        "PODES PAUSAR COM P",
        "REINICIAR COM R"
    };
    
    for (size_t i = 0; i < rules.size(); ++i) {
        float ruleY = rulesTextY - i * rulesLineSpacing;
        float ruleWidth = getTextWidth(rulesTextSize, rules[i]);
        float ruleX = panel1X + panel1Width / 2.0f - ruleWidth / 2.0f;
        // Garante que não ultrapassa as bordas
        ruleX = std::max(panel1X + rulesPadding, std::min(ruleX, panel1X + panel1Width - rulesPadding - ruleWidth));
        // Adiciona um pequeno destaque visual para cada regra
        renderQuad(ruleX - 15.0f, ruleY + rulesTextSize * 0.3f, 8.0f, 8.0f, accentCyan, 0.8f); // Indicador visual
        renderText(ruleX, ruleY, rulesTextSize, rules[i], textNormal);
    }
    
    // ========================================================================
    // PAINEL 2: TECLAS (lado direito)
    // ========================================================================
    float panel2Width = 500.0f;
    float panel2Height = 450.0f;
    float panel2X = centerX + 30.0f;
    float panel2Y = centerY - panel2Height / 2.0f + 40.0f;
    
    // Sombra do painel 2 (melhorada com múltiplas camadas)
    renderQuad(panel2X + shadowOffset, panel2Y - shadowOffset, 
               panel2Width, panel2Height, 
               glm::vec3(0.0f, 0.0f, 0.0f), 0.7f); // Sombra externa
    renderQuad(panel2X + shadowOffset * 0.5f, panel2Y - shadowOffset * 0.5f, 
               panel2Width, panel2Height, 
               glm::vec3(0.0f, 0.0f, 0.0f), 0.4f); // Sombra interna
    
    // Painel 2 com gradiente melhorado
    renderQuad(panel2X, panel2Y, panel2Width, panel2Height, 
               panelColor, 0.98f);
    renderQuad(panel2X, panel2Y, panel2Width, panel2Height * 0.3f, 
               panelGradient, 0.6f); // Gradiente mais visível
    
    // Borda externa brilhante melhorada (laranja com brilho)
    renderQuad(panel2X - outerBorder, panel2Y - outerBorder, 
               panel2Width + 2*outerBorder, outerBorder, 
               accentOrange, 1.0f);
    renderQuad(panel2X - outerBorder, panel2Y + panel2Height, 
               panel2Width + 2*outerBorder, outerBorder, 
               accentOrange, 1.0f);
    renderQuad(panel2X - outerBorder, panel2Y, 
               outerBorder, panel2Height, 
               accentOrange, 1.0f);
    renderQuad(panel2X + panel2Width, panel2Y, 
               outerBorder, panel2Height, 
               accentOrange, 1.0f);
    // Brilho interno nas bordas
    renderQuad(panel2X - outerBorder + innerGlow, panel2Y - outerBorder + innerGlow, 
               panel2Width + 2*(outerBorder - innerGlow), innerGlow, 
               glm::vec3(1.0f, 0.85f, 0.5f), 0.6f);
    renderQuad(panel2X - outerBorder + innerGlow, panel2Y + panel2Height - innerGlow, 
               panel2Width + 2*(outerBorder - innerGlow), innerGlow, 
               glm::vec3(1.0f, 0.85f, 0.5f), 0.6f);
    renderQuad(panel2X - outerBorder + innerGlow, panel2Y, 
               innerGlow, panel2Height, 
               glm::vec3(1.0f, 0.85f, 0.5f), 0.6f);
    renderQuad(panel2X + panel2Width - innerGlow, panel2Y, 
               innerGlow, panel2Height, 
               glm::vec3(1.0f, 0.85f, 0.5f), 0.6f);
    
    // Texto das teclas (com padding para não tocar nas bordas) - título removido
    float keysTextY = panel2Y + panel2Height - 50.0f;
    float keysTextSize = MENU_TEXT_SIZE * 0.4f;
    float keysLineSpacing = 35.0f;
    float keysPadding = 40.0f; // Padding para não tocar nas bordas
    
    std::vector<std::string> keys = {
        "W - ACELERAR",
        "S - TRAVAO E RE",
        "ESPACO - TRAVAO",
        "A/D - VIRAR",
        "Q/E - MUDANCA",
        "P - PAUSAR",
        "R - REINICIAR",
        "V - CAMERA",
        "ESC - SAIR"
    };
    
    for (size_t i = 0; i < keys.size(); ++i) {
        float keyY = keysTextY - i * keysLineSpacing;
        float keyWidth = getTextWidth(keysTextSize, keys[i]);
        float keyX = panel2X + panel2Width / 2.0f - keyWidth / 2.0f;
        // Garante que não ultrapassa as bordas
        keyX = std::max(panel2X + keysPadding, std::min(keyX, panel2X + panel2Width - keysPadding - keyWidth));
        // Adiciona um pequeno destaque visual para cada tecla
        renderQuad(keyX - 15.0f, keyY + keysTextSize * 0.3f, 8.0f, 8.0f, accentOrange, 0.8f); // Indicador visual
        renderText(keyX, keyY, keysTextSize, keys[i], textNormal);
    }
    
    // ========================================================================
    // RECORDES (abaixo dos painéis)
    // ========================================================================
    float recordsY = panel1Y - 100.0f; // Mais espaço abaixo dos painéis
    float recordsSpacing = 45.0f; // Espaçamento ajustado
    float recordTextSize = MENU_TEXT_SIZE * 0.45f;
    
    if (recordsManager) {
        RecordsManager* rm = static_cast<RecordsManager*>(recordsManager);
        
        // Título "RECORDES" removido conforme solicitado
        
        // Recorde de 1 volta (só mostra se houver recorde)
        const Record& r1 = rm->getRecord(1);
        if (r1.valid) {
            std::string record1Text = "1 VOLTA: " + RecordsManager::formatTime(r1.time) + " - " + r1.date;
            float r1Width = getTextWidth(recordTextSize, record1Text);
            float r1X = centerX - r1Width / 2.0f;
            renderText(r1X, recordsY, recordTextSize, record1Text, textNormal);
            recordsY -= recordsSpacing * 0.8f;
        }
        
        // Recorde de 2 voltas (só mostra se houver recorde)
        const Record& r2 = rm->getRecord(2);
        if (r2.valid) {
            std::string record2Text = "2 VOLTAS: " + RecordsManager::formatTime(r2.time) + " - " + r2.date;
            float r2Width = getTextWidth(recordTextSize, record2Text);
            float r2X = centerX - r2Width / 2.0f;
            renderText(r2X, recordsY, recordTextSize, record2Text, textNormal);
            recordsY -= recordsSpacing * 0.8f;
        }
        
        // Recorde de 3 voltas (só mostra se houver recorde)
        const Record& r3 = rm->getRecord(3);
        if (r3.valid) {
            std::string record3Text = "3 VOLTAS: " + RecordsManager::formatTime(r3.time) + " - " + r3.date;
            float r3Width = getTextWidth(recordTextSize, record3Text);
            float r3X = centerX - r3Width / 2.0f;
            renderText(r3X, recordsY, recordTextSize, record3Text, textNormal);
        }
    }
    
    // ========================================================================
    // BOTÃO VOLTAR (na parte inferior - posicionado para não sobrepor texto)
    // ========================================================================
    std::vector<std::string> items = {"VOLTAR"};
    // Calcula a posição Y baseada no último recorde renderizado, com espaço suficiente
    float startY = recordsY - 100.0f; // Espaço suficiente abaixo dos recordes para não sobrepor
    // Garante que está sempre visível e não sobrepõe nada
    if (startY < 150.0f) {
        startY = 150.0f; // Posição mínima para garantir visibilidade
    }
    
    for (size_t i = 0; i < items.size(); ++i) {
        float itemY = startY - i * (MENU_ITEM_HEIGHT + MENU_ITEM_SPACING);
        
        // Calcula largura do texto para centralizar
        float textWidth = getTextWidth(MENU_TEXT_SIZE, items[i]);
        float itemX = centerX - textWidth / 2.0f;
        float itemBoxWidth = std::max(140.0f, textWidth + 120.0f);
        
        // Fundo do item selecionado (com efeitos melhorados)
        if (static_cast<int>(i) == selectedIndex) {
            renderQuad(centerX - itemBoxWidth/2.0f + 6.0f, itemY - 6.0f, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.0f, 0.0f, 0.0f), 0.6f); // Sombra externa
            renderQuad(centerX - itemBoxWidth/2.0f + 3.0f, itemY - 3.0f, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.0f, 0.0f, 0.0f), 0.4f); // Sombra interna
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.25f, 0.2f, 0.4f), 0.9f); // Fundo
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT * 0.4f, 
                       glm::vec3(0.35f, 0.3f, 0.55f), 0.6f); // Gradiente
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, 3.0f, accentPurple, 0.8f); // Brilho
            float borderThick = 3.0f;
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, borderThick, accentPurple, 1.0f); // Borda topo
            renderQuad(centerX - itemBoxWidth/2.0f, itemY + MENU_ITEM_HEIGHT - borderThick, itemBoxWidth, borderThick, accentPurple, 1.0f); // Borda base
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, borderThick, MENU_ITEM_HEIGHT, accentPurple, 0.8f); // Esquerda
            renderQuad(centerX + itemBoxWidth/2.0f - borderThick, itemY, borderThick, MENU_ITEM_HEIGHT, accentPurple, 0.8f); // Direita
            // Seta (roxo brilhante)
            renderQuad(centerX - itemBoxWidth/2.0f - 20.0f, itemY + MENU_ITEM_HEIGHT/2 - 10.0f, 
                       20.0f, 20.0f, accentPurple, 1.0f);
            renderQuad(centerX - itemBoxWidth/2.0f - 17.0f, itemY + MENU_ITEM_HEIGHT/2 - 7.0f, 
                       14.0f, 14.0f, glm::vec3(0.9f, 0.7f, 1.0f), 0.7f); // Brilho na seta
        } else {
            renderQuad(centerX - itemBoxWidth/2.0f, itemY, itemBoxWidth, MENU_ITEM_HEIGHT, 
                       glm::vec3(0.1f, 0.15f, 0.22f), 0.3f);
        }
        
        // Texto do item (texto real - CENTRALIZADO)
        glm::vec3 textColor = (static_cast<int>(i) == selectedIndex) ? 
            accentPurple : textNormal;
        renderText(itemX, itemY + MENU_ITEM_HEIGHT/2 - MENU_TEXT_SIZE/2, 
                   MENU_TEXT_SIZE, items[i], textColor);
    }
    
}

// ============================================================================
// CRIAÇÃO DO SHADER
// ============================================================================

bool Menu::createShader() {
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
        std::cerr << "Menu Vertex shader compilation failed: " << infoLog << std::endl;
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
        std::cerr << "Menu Fragment shader compilation failed: " << infoLog << std::endl;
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
        std::cerr << "Menu Shader program linking failed: " << infoLog << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
        return false;
    }
    
    // Limpa shaders
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    // Cache uniform locations
    screenSizeLoc = glGetUniformLocation(shaderProgram, "screenSize");
    colorLoc = glGetUniformLocation(shaderProgram, "color");
    alphaLoc = glGetUniformLocation(shaderProgram, "alpha");
    
    std::cout << "Menu shader uniforms: screenSize=" << screenSizeLoc 
              << ", color=" << colorLoc << ", alpha=" << alphaLoc << std::endl;
    
    return true;
}
