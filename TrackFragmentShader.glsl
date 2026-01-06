#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D texture1;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;
uniform vec3 baseColor;
uniform bool hasTexture;
uniform vec2 uvScale;
uniform bool alphaTest;
uniform float alphaCutoff;

void main() {
    // Ambient
    float ambientStrength = 0.4;
    vec3 ambient = ambientStrength * lightColor;
    
    // Diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    
    // Specular
    float specularStrength = 0.2;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 16.0);
    vec3 specular = specularStrength * spec * lightColor;
    
    vec4 texColor = vec4(1.0);
    if (hasTexture) {
        texColor = texture(texture1, TexCoord * uvScale);
    }
    if (alphaTest && texColor.a < alphaCutoff) {
        discard;
    }
    vec3 albedo = texColor.rgb * baseColor;
    vec3 result = (ambient + diffuse + specular) * albedo;
    
    FragColor = vec4(result, texColor.a);
}
