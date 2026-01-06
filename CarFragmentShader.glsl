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
uniform sampler2D metallicMap;
uniform sampler2D roughnessMap;
uniform bool hasMetallic;
uniform bool hasRoughness;

void main() {
    // Ambient
    float ambientStrength = 0.3;
    vec3 ambient = ambientStrength * lightColor;
    
    // Diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    
    // Specular
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    
    vec4 texColor = vec4(1.0);
    if (hasTexture) {
        texColor = texture(texture1, TexCoord * uvScale);
    }
    vec3 albedo = texColor.rgb * baseColor;
    float metallic = hasMetallic ? texture(metallicMap, TexCoord * uvScale).r : 0.0;
    float roughness = hasRoughness ? texture(roughnessMap, TexCoord * uvScale).r : 0.6;
    float specularStrength = mix(0.5, 0.05, clamp(roughness, 0.0, 1.0));
    vec3 specColor = mix(vec3(0.04), albedo, clamp(metallic, 0.0, 1.0));
    vec3 specular = specularStrength * spec * lightColor * specColor;
    vec3 diffuseTerm = (1.0 - clamp(metallic, 0.0, 1.0)) * diffuse;
    vec3 result = (ambient + diffuseTerm) * albedo + specular;
    
    FragColor = vec4(result, texColor.a);
}
