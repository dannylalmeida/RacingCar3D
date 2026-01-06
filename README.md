# Car Racing 3D

Projeto de corrida 3D desenvolvido para a disciplina de Computação Gráfica. Um jogo de corrida de carros implementado com Modern OpenGL, GLM, GLFW e GLEW.

## 📋 Descrição

Este projeto implementa um jogo de corrida 3D onde o jogador controla um carro numa pista com obstáculos. O jogo está construído sobre uma base sólida de gráficos 3D e interação, utilizando tecnologias modernas de OpenGL conforme especificado no enunciado.

## 🛠️ Tecnologias Utilizadas

- **Modern OpenGL** (Core Profile 3.3+)
- **GLM** (OpenGL Mathematics)
- **GLFW** (Window and Input Management)
- **GLEW** (OpenGL Extension Wrangler)
- **C++17**

## 🚀 Como Compilar e Executar

```sh
make
make run
```

O binário será gerado em `build/bin/CarRacing3D`.

### Dependências

- Compilador C++17 (GCC/Clang)
- OpenGL 3.3+
- GLFW3
- GLEW
- GLM

No Ubuntu/Debian:
```sh
sudo apt-get install libglfw3-dev libglew-dev libglm-dev
```

## 🎮 Controlos

- **`W`**: Acelerar
- **`S`**: Travão forte + Marcha-atrás
- **`Space`**: Travão forte
- **`A` / `D`**: Virar esquerda/direita (só roda quando há movimento)
- **`Q` / `E`**: Reduzir/Aumentar mudança (gear)
- **`P`**: Pausar/Despausar o jogo
- **`R`**: Resetar/Reiniciar a corrida (volta à linha de partida)
- **`V`**: Alternar entre modos de câmera (Terceira Pessoa / Primeira Pessoa / Perseguidora / Livre)
- **`M`**: Imprimir posição do carro no terminal
- **`C`**: Ligar/Desligar backface culling
- **`F2`**: Debug de colisão (mostra material no terminal)
- **`ESC`**: Sair

---

## ✅ IMPLEMENTAÇÃO CONFORME ENUNCIADO

### 1. Iluminação, Materiais e Shading ✅ **COMPLETO**

**Requisito do Enunciado**: *"Illumination, materials, and shading. This is important to create realism and to take most of car racing game."*

#### ✅ Implementado:

- **Sistema de Iluminação Phong Completo**:
  - ✅ Componente **Ambient** (iluminação ambiente) - `ambientStrength = 0.3-0.4`
  - ✅ Componente **Diffuse** (iluminação difusa baseada em normais) - cálculo com `dot(norm, lightDir)`
  - ✅ Componente **Specular** (reflexos especulares) - cálculo com `pow(dot(viewDir, reflectDir), shininess)`
  - ✅ Shaders separados para carro (`CarFragmentShader.glsl`) e pista (`TrackFragmentShader.glsl`)
  
- **Materiais PBR (Physically Based Rendering)**:
  - ✅ Suporte a mapas **Metallic** (metálicos) - textura dedicada
  - ✅ Suporte a mapas **Roughness** (rugosidade) - textura dedicada
  - ✅ Mistura adequada de componentes difusos e especulares baseada em propriedades físicas
  - ✅ Cálculo de `specColor` baseado em `metallic` (interpolação entre `vec3(0.04)` e `albedo`)
  - ✅ `specularStrength` variável baseado em `roughness`
  
- **Shaders Customizados**:
  - ✅ `CarFragmentShader.glsl` e `CarVertexShader.glsl` - Shaders específicos para o carro com PBR
  - ✅ `TrackFragmentShader.glsl` e `TrackVertexShader.glsl` - Shaders específicos para a pista
  - ✅ Transformação de normais com `transpose(inverse(model))` para suportar escalas não uniformes

**Status**: ✅ **COMPLETO** - Sistema de iluminação Phong implementado com materiais PBR avançados.

---

### 2. Texturing ✅ **COMPLETO**

**Requisito do Enunciado**: *"Texturing. Texturing is also important to foster scene realism."*

#### ✅ Implementado:

- **Sistema de Texturas Completo**:
  - ✅ Carregamento de texturas via `stb_image` (biblioteca incluída)
  - ✅ Suporte a texturas difusas (albedo) - `texture1` uniform
  - ✅ Suporte a texturas Metallic e Roughness (PBR)
  - ✅ Mapeamento UV com escalas configuráveis (`uvScale` uniform)
  - ✅ Cache de texturas para otimização (texturas carregadas uma vez e reutilizadas)
  - ✅ Alpha testing para transparências (`alphaTest` e `alphaCutoff` uniforms)
  - ✅ Múltiplas texturas por material (GL_TEXTURE0, GL_TEXTURE1, GL_TEXTURE2)

- **Materiais**:
  - ✅ Carregamento de materiais a partir de ficheiros `.mtl`
  - ✅ Associação automática de texturas aos materiais
  - ✅ Fallback para texturas brancas quando não encontradas
  - ✅ Suporte a múltiplos materiais por modelo (múltiplos meshes)

**Status**: ✅ **COMPLETO** - Sistema de texturas robusto com suporte a múltiplas texturas e materiais.

---

### 3. Interaction ✅ **COMPLETO**

**Requisito do Enunciado**: *"Interaction. Handling your car against enemies/police officers/ competitors through input devices like a mouse or keys is a must in this project."*

#### ✅ Implementado:

- **Controlo do Carro**:
  - ✅ Aceleração e travagem (teclas W, S, Space)
  - ✅ Direção tipo "bicycle model" (modelo de bicicleta) para realismo
  - ✅ Sistema de mudanças (gears) com 5 níveis (Q/E para reduzir/aumentar)
  - ✅ Marcha-atrás (tecla S)
  - ✅ Rotação apenas quando há movimento (realismo físico)
  - ✅ Física de movimento com velocidade, aceleração e atrito

- **Câmera**:
  - ✅ Sistema de múltiplas câmeras com 4 modos diferentes:
    - **Terceira Pessoa** (padrão): Vista clássica atrás do carro
    - **Primeira Pessoa**: Vista dentro do carro (imersiva)
    - **Perseguidora**: Vista mais próxima e dinâmica
    - **Livre**: Câmera controlada pelo rato (para debug/exploração)
  - ✅ Alternância entre modos com a tecla `V`
  - ✅ Tremor de câmera em colisões (screen shake) com decaimento suave
  - ✅ Câmera segue o carro dinamicamente

- **Input Handling**:
  - ✅ Processamento de teclado via GLFW (`key_callback`)
  - ✅ Múltiplos controlos configuráveis
  - ✅ Suporte a teclas mantidas pressionadas (`GLFW_REPEAT`)
  - ✅ Sistema de pause/despause (tecla P)
  - ✅ Sistema de reset (tecla R)

**Status**: ✅ **COMPLETO** - Sistema de interação completo com múltiplos modos de câmera e controlos realistas.

---

### 4. Gráficos 3D ✅ **COMPLETO**

**Requisito Implícito**: O projeto deve ser 3D (não 2D) - *"In case a student presents a 2D version (rather than a 3D one) of a car racing game, a cut of 2 out of 10 marks will affect your final grade."*

#### ✅ Implementado:

- **Carregamento de Modelos**:
  - ✅ Parser OBJ completo (`objloader.cpp`)
  - ✅ Suporte a múltiplos meshes por modelo
  - ✅ Carregamento de normais e coordenadas UV
  - ✅ Carregamento de vértices e índices
  - ✅ Carregamento de materiais (.mtl)

- **Rendering**:
  - ✅ Renderização eficiente com VAOs e VBOs
  - ✅ Depth testing (`GL_DEPTH_TEST`)
  - ✅ Backface culling configurável (tecla C)
  - ✅ Blending para efeitos de partículas (`GL_BLEND`)
  - ✅ Matrizes de transformação (model, view, projection)
  - ✅ Sistema de coordenadas 3D completo

**Status**: ✅ **COMPLETO** - Projeto totalmente 3D com renderização eficiente.

---

### 5. Sistema de Colisões ✅ **COMPLETO**

**Requisito Implícito**: Necessário para gameplay funcional.

#### ✅ Implementado:

- **Detecção de Colisões**:
  - ✅ Sistema de AABB (Axis-Aligned Bounding Boxes) por material
  - ✅ Colisões com limites da pista (bounds checking)
  - ✅ Colisões com obstáculos (barreiras, postes, cercas, etc.)
  - ✅ Ajustes finos por tipo de material (barreiras vs outros objetos)
  - ✅ Remoção de colisões falsas (pneus excluídos, objetos muito altos/baixos)
  - ✅ Verificação de altura para evitar colisões com objetos elevados
  - ✅ Sistema de células de material para otimização

- **Física**:
  - ✅ Paragem do carro em colisões
  - ✅ Efeitos visuais de colisão (faíscas/explosões)
  - ✅ Resolução de colisões empurrando o carro para fora dos obstáculos

**Status**: ✅ **COMPLETO** - Sistema de colisões robusto e otimizado.

---

### 6. Efeitos Especiais ✅ **MELHORADO** (Notas Extras)

**Requisito do Enunciado**: *"Special effects and add-ons. Special effects are not required in this game. But doing that leads to extra marks in your grade. For example, a car crash on the racing track resulting in an explosion."*

#### ✅ Implementado:

- **Sistema de Partículas Melhorado**:
  - ✅ **Faíscas (sparks) em colisões** - Sistema completo e melhorado
  - ✅ **Múltiplas fases de partículas**:
    - Fase 1: Faíscas rápidas e brilhantes (80-240 partículas, vida 0.3-0.7s)
    - Fase 2: Partículas médias - fogo/fumo (60-180 partículas, vida 0.8-2.0s)
    - Fase 3: Partículas lentas - resíduos (40-120 partículas, vida 1.5-3.5s)
  - ✅ **Até 512 partículas simultâneas** (aumentado de 256)
  - ✅ **Intensidade variável** baseada na velocidade da colisão
  - ✅ **Renderização de partículas** com shader dedicado (`spark.vert`, `spark.frag`)
  - ✅ **Física de partículas melhorada**:
    - Gravidade variável (partículas rápidas têm menos gravidade)
    - Resistência do ar realista (baseada na velocidade)
    - Velocidades e direções aleatórias para realismo

- **Sistema de Fumo do Escape**:
  - ✅ Rastros de fumo do escape (fumo cinza saindo da parte traseira do carro)
  - ✅ Até 200 partículas de fumo simultâneas
  - ✅ Intensidade baseada na velocidade do carro
  - ✅ Renderização com shader dedicado (`smoke.vert`, `smoke.frag`)
  - ✅ Física de fumo (sobe e se dissipa)

- **Efeitos de Câmera**:
  - ✅ Screen shake em colisões com decaimento suave
  - ✅ Intensidade do shake baseada na velocidade da colisão

**Status**: ✅ **MELHORADO** - Sistema de efeitos especiais avançado com múltiplas fases de partículas, muito além do requisito mínimo.

---

### 7. Sistema de Jogo ✅ **COMPLETO**

**Requisito do Enunciado**: *"you need to be a practical engineer dedicated to producing a playable 3D car game"*

#### ✅ Implementado:

- **Sistema de Voltas e Tempo**:
  - ✅ **Sistema de Voltas (Laps)**: Implementado com detecção de linha de meta
  - ✅ **Cronómetro**: Tempo total e tempo por volta
  - ✅ **Melhor Tempo**: Rastreamento do melhor tempo de volta
  - ✅ **Critérios de Vitória**: Corrida termina após completar número definido de voltas (padrão: 3)
  - ✅ **GameState**: Sistema completo de gestão de estado do jogo (`GameState` class)
  - ✅ **HUD no Terminal**: Exibe velocidade, mudança, volta atual e tempo

- **Detecção de Linha de Meta**:
  - ✅ **`checkFinishLineCrossing()`**: Detecta quando o carro cruza a linha de meta
  - ✅ **Direção Correta**: Só conta voltas quando cruza no sentido correto
  - ✅ **Prevenção de Múltiplas Detecções**: Sistema evita detecções duplicadas

- **HUD Visual na Tela**:
  - ✅ **HUD gráfico renderizado** na tela (não apenas terminal)
  - ✅ **Painel visual** com fundo semi-transparente e bordas
  - ✅ **Barra de velocidade visual** (verde/amarelo/vermelho conforme velocidade)
  - ✅ **Barra de mudança (gear) visual**
  - ✅ **Barra de voltas visual**
  - ✅ **Barra de tempo visual**
  - ✅ **Indicador de corrida terminada** (vermelho piscante)
  - ✅ Renderização com shader dedicado (`hud.vert`, `hud.frag`)

- **Sistema de Pause e Reset**:
  - ✅ Sistema de pause (tecla P) - pausa física e temporizador
  - ✅ Sistema de reset (tecla R) - reinicia corrida à linha de partida

**Status**: ✅ **COMPLETO** - Jogo totalmente jogável com sistema de voltas, tempo e HUD visual.

---

## ❌ O QUE FALTA IMPLEMENTAR

### 1. Componentes Opcionais do Enunciado

#### 1.2. Menu Principal ✅ **IMPLEMENTADO**
- ✅ **Menu de início**: Tela de menu antes de começar o jogo (Menu Principal)
- ✅ **Menu de pause visual**: Menu gráfico quando pausa (tecla P)
- ✅ **Menu de opções**: Menu de opções (estrutura básica implementada)
- ✅ **Navegação**: Navegação com setas (W/S ou ↑/↓) e seleção com Enter/Space
- ✅ **Renderização visual**: Menus renderizados com quads coloridos (similar ao HUD)
- ✅ **Estados do jogo**: Sistema completo de estados (MENU_PRINCIPAL, JOGANDO, PAUSE, OPCOES)

#### 1.3. Renderização de Texto ❌
- ❌ **Sistema de texto**: Renderização de texto na tela (FreeType, stb_truetype, ou similar)

- **Nota**: HUD visual existe mas usa quads coloridos, não texto real

---

### 2. Melhorias Avançadas (Para Notas Extras)

#### 2.1. Iluminação Avançada ⚠️ **PARCIAL**
- ⚠️ **Múltiplas Luzes**: Atualmente apenas uma luz direcional/posicional
  - Sistema de múltiplas fontes de luz não implementado
  - Iluminação dinâmica (faróis do carro, lâmpadas da pista) não implementado
- ❌ **Sombras**: Não implementado
  - Shadow mapping não implementado
  - Sombras suaves (soft shadows) não implementado

#### 2.2. Efeitos Visuais Avançados ❌
- ❌ **Bloom/glow effects**: Não implementado
- ❌ **Motion blur**: Não implementado
- ❌ **Post-processing effects**: Não implementado
- ❌ **Color grading**: Não implementado

#### 2.3. Efeitos de Partículas Adicionais ⚠️ **PARCIAL**
- ✅ **Rastros de fumo do escape**: Implementado
- ❌ **Partículas de poeira/terra**: Ao andar fora da pista não implementado
- ❌ **Rastros de pneus**: Marcas de derrapagem não implementadas

#### 2.4. Áudio ❌
- ❌ **Sistema de Som**: Não implementado
  - Motor do carro
  - Sons de colisão
  - Música de fundo
  - Efeitos sonoros diversos
- **Nota**: Requer biblioteca adicional (OpenAL, SDL_mixer, etc.)

#### 2.5. Melhorias de Gameplay ❌
- ❌ **Múltiplas Pistas**: Sistema para carregar diferentes pistas não implementado
- ❌ **Sistema de Respawn**: Reset de posição após colisão forte não implementado
- ❌ **Sistema de Vidas**: Sistema de vidas ou penalizações não implementado
- ❌ **Power-ups**: Itens especiais na pista não implementados

#### 2.6. Otimizações Avançadas ⚠️ **PARCIAL**
- ⚠️ **Culling Avançado**: 
  - Frustum culling básico existe, mas pode ser melhorado
  - Occlusion culling não implementado
- ❌ **LOD (Level of Detail)**: Modelos com diferentes níveis de detalhe não implementado
- ⚠️ **Debug Mode**: 
  - Debug de colisão (`F2`) ainda presente (deve ser removido na versão final)
  - Limpeza de código de debug necessária

---

## 💡 SUGESTÕES PARA MELHORAR O TRABALHO

### Prioridade Alta (Para Completar Requisitos Básicos)

1. ✅ **Sistema de Voltas e Tempo** - ✅ **COMPLETO**
2. ✅ **HUD Visual** - ✅ **COMPLETO**
3. ✅ **Efeitos Especiais (Explosões)** - ✅ **MELHORADO**

### Prioridade Média (Para Notas Extras)

4. **Menu Principal** ⭐⭐
   - Menu simples com opções "Jogar", "Sair"
   - Tela de pause visual (menu gráfico)
   - Pode usar renderização de quads simples (similar ao HUD)

5. **Múltiplas Luzes** ⭐
   - Implementar um sistema de gerenciamento de luzes
   - Faróis do carro que iluminam à frente
   - Iluminação da pista (lâmpadas)

6. **Sombras Básicas** ⭐
   - Shadow mapping simples
   - Adiciona muito realismo à cena

7. **Renderização de Texto** ⭐
   - Sistema para renderizar texto na tela (FreeType, stb_truetype)
   - Melhoraria significativamente o HUD

### Prioridade Baixa (Nice to Have)

8. **Sistema de Áudio**
   - Biblioteca como OpenAL, SDL_mixer, ou similar
   - Sons básicos do motor e colisões

9. **Post-Processing Effects**
   - Bloom
   - Motion blur
   - Color grading

10. **Física Mais Realista**
    - Física de roda individual
    - Sistema de suspensão
    - Derrapagem mais realista

11. **Sistema de Save/Load**
    - Salvar melhores tempos
    - Recordes por pista

12. **IA Básica para Carros Inimigos**
    - Sistema simples de pathfinding
    - Carros que seguem a pista

---

## 📝 Notas Técnicas

- As colisões são calculadas com AABBs por células de material (em XZ)
- O raio de colisão do carro é reduzido para minimizar falsos positivos
- O debug de colisão (`F2`) é temporário e deve ser removido na versão final
- O sistema de partículas de faíscas usa blending aditivo
- O modelo de direção "bicycle" simula o comportamento real de um carro ao virar
- O sistema de partículas suporta até 512 faíscas e 200 partículas de fumo simultâneas
- O HUD visual renderiza quads coloridos (não texto real) para evitar dependências externas

---

## 🎯 Resumo do Status

### ✅ Requisitos Obrigatórios do Enunciado

| Requisito | Status | Observações |
|-----------|--------|-------------|
| **Iluminação, Materiais e Shading** | ✅ **COMPLETO** | Phong completo + PBR |
| **Texturing** | ✅ **COMPLETO** | Múltiplas texturas + materiais |
| **Interaction** | ✅ **COMPLETO** | Múltiplas câmeras + controlos |
| **Gráficos 3D** | ✅ **COMPLETO** | Projeto totalmente 3D |
| **Jogo Jogável** | ✅ **COMPLETO** | Sistema de voltas + HUD |

### ✅ Requisitos Opcionais (Notas Extras)

| Requisito | Status | Observações |
|-----------|--------|-------------|
| **Efeitos Especiais** | ✅ **MELHORADO** | Explosões com múltiplas fases, 512 partículas |
| **Novelty** | ✅ **PARCIAL** | PBR, múltiplas câmeras, HUD visual |

### ❌ Melhorias Futuras

- Menu principal
- Múltiplas luzes e sombras
- Renderização de texto
- Áudio
- IA para carros inimigos

---

**Status Final do Projeto**: 
- ✅ **Todos os requisitos obrigatórios COMPLETOS**
- ✅ **Efeitos especiais MELHORADOS** (múltiplas fases, até 512 partículas, física realista)
- ✅ **Sistema de jogo COMPLETO** (voltas, tempo, HUD visual, pause, reset)
- ✅ **Sistema de múltiplas câmeras IMPLEMENTADO** (4 modos: terceira pessoa, primeira pessoa, perseguidora, livre)
- ⚠️ **Melhorias opcionais disponíveis** para notas extras (menu, sombras, múltiplas luzes, texto)

---

## 📚 Estrutura do Projeto

```
Car3D-main/
├── src/              # Código fonte C++
│   ├── main.cpp      # Loop principal, input, rendering
│   ├── car.cpp       # Lógica do carro
│   ├── track.cpp     # Lógica da pista e colisões
│   ├── camera.cpp    # Sistema de câmera
│   ├── shader.cpp    # Carregamento de shaders
│   ├── texture.cpp   # Carregamento de texturas
│   ├── objloader.cpp # Parser OBJ
│   ├── collision.cpp # Detecção de colisões
│   ├── gamestate.cpp # Estado do jogo (voltas, tempo)
│   └── hud.cpp       # Renderização do HUD
├── common/           # Headers
│   ├── car.hpp
│   ├── track.hpp
│   ├── camera.hpp
│   ├── gamestate.hpp
│   ├── hud.hpp
│   └── collision.hpp
├── *.glsl            # Shaders (Car, Track, Spark, Smoke, HUD)
├── assets/           # Modelos 3D, texturas, materiais
├── Makefile          # Sistema de build
└── README.md         # Este ficheiro
```

---

**Desenvolvido para a disciplina de Computação Gráfica**
