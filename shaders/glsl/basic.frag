#version 460 core
in vec3 vNormal;
in vec2 vTexCoord;

layout(binding = 1) uniform sampler2D uAlbedo;
out vec4 outColor;

void main() {
    vec3 n = normalize(vNormal);
    vec3 lightDir = normalize(vec3(0.4, 0.8, 0.2));
    float ndotl = max(dot(n, lightDir), 0.15);
    vec3 albedo = texture(uAlbedo, vTexCoord).rgb;
    outColor = vec4(albedo * ndotl, 1.0);
}
