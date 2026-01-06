#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in float aLife;
layout(location = 2) in float aSize;

out float vLife;
out float vSize;

uniform mat4 view;
uniform mat4 projection;

void main() {
    vLife = aLife;
    vSize = aSize;
    gl_Position = projection * view * vec4(aPos, 1.0);
    gl_PointSize = 15.0 * vSize; // Tamanho baseado no tamanho da partícula
}

