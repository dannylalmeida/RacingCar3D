#version 330 core
in float vLife;
out vec4 FragColor;

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float dist = dot(uv, uv);
    if (dist > 1.0) {
        discard;
    }
    float alpha = clamp(vLife * 2.0, 0.0, 1.0) * (1.0 - dist);
    vec3 color = vec3(1.0, 0.8, 0.2);
    FragColor = vec4(color, alpha);
}
