#version 330 core
in float vLife;
in float vSize;
out vec4 FragColor;

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float dist = dot(uv, uv);
    if (dist > 1.0) {
        discard;
    }
    
    // Fumo mais suave e difuso que as faíscas
    float alpha = clamp(vLife * 1.2f, 0.0, 1.0) * (1.0 - dist * dist); // Alpha mais alto para melhor visibilidade
    // Cor cinza (fumo) - mais visível
    vec3 color = vec3(0.4, 0.4, 0.4) * (0.8 + vLife * 0.2); // Cor mais clara para melhor visibilidade
    FragColor = vec4(color, alpha);
}

