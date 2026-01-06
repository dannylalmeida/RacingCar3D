#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in float aLife;

out float vLife;

uniform mat4 view;
uniform mat4 projection;

void main() {
    vLife = aLife;
    gl_Position = projection * view * vec4(aPos, 1.0);
    gl_PointSize = 6.0;
}
