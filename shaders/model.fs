#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
};
uniform Material material;

uniform vec3 lightDir;
uniform vec3 lightColor;
uniform vec3 viewPos;
uniform float shininess;
uniform float ambientStrength;
uniform float diffuseStrength;
uniform float specularStrength;
uniform bool discardBlue;
uniform float discardSeaBelowY;

uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;

void main() {
    vec4 diffTex = texture(material.texture_diffuse1, TexCoords);
    if (diffTex.a < 0.01) {
        diffTex = vec4(0.7, 0.7, 0.7, 1.0);
    }

    // Remove ocean-colored parts from the island texture while preserving inland greens.
    if (discardBlue) {
        float brightness = dot(diffTex.rgb, vec3(0.299, 0.587, 0.114));
        bool blueWater = diffTex.b > diffTex.r * 1.18 && diffTex.b > diffTex.g * 1.05;
        bool blackSeaPatch = brightness < 0.09 && diffTex.b >= diffTex.r * 0.80;
        if (FragPos.y < discardSeaBelowY && (blueWater || blackSeaPatch)) {
            discard;
        }
    }

    vec3 norm = normalize(Normal);
    vec3 lightD = normalize(-lightDir);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 halfDir = normalize(lightD + viewDir);

    float diff = max(dot(norm, lightD), 0.0);
    float spec = pow(max(dot(norm, halfDir), 0.0), shininess);
    float fresnel = pow(1.0 - max(dot(norm, viewDir), 0.0), 4.0);

    vec3 ambient = ambientStrength * vec3(1.0);
    vec3 diffuse = diff * lightColor * diffuseStrength;
    vec3 specular = (spec + fresnel * 0.08) * lightColor * specularStrength;

    // No global gamma/exposure here; keep source textures close to their original color.
    vec3 result = (ambient + diffuse) * diffTex.rgb + specular;

    float dist = length(viewPos - FragPos);

    float fogFactor = (dist - fogNear) / (fogFar - fogNear);
    fogFactor = clamp(fogFactor, 0.0, 1.0);

    vec3 foggedResult = mix(result, fogColor, fogFactor);

    FragColor = vec4(clamp(foggedResult, 0.0, 1.0), 1.0);
}
