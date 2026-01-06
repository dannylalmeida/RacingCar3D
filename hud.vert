#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

uniform vec2 screenSize;

out vec2 TexCoord;

void main() {
    // Converte coordenadas de pixel para coordenadas normalizadas [-1, 1]
    vec2 pos = (aPos / screenSize) * 2.0 - 1.0;
    pos.y = -pos.y; // Inverte Y para coordenadas de tela
    
    gl_Position = vec4(pos, 0.0, 1.0);
    TexCoord = aTexCoord;
}

