#pragma once

namespace engine::render::shaders {

inline constexpr const char* kBasicVertGlsl = R"(#version 460 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

layout(std140, binding = 0) uniform FrameUBO {
    mat4 uViewProjection;
    mat4 uModel;
    vec3 uCameraPos;
    float uTime;
    vec3 uSunDir;
    float uSunIntensity;
    vec3 uSunColor;
    float uExposure;
    vec3 uAmbient;
    float uPad;
};

out vec3 vNormal;
out vec2 vTexCoord;
out vec3 vWorldPos;

void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPos = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    vTexCoord = aTexCoord;
    gl_Position = uViewProjection * world;
}
)";

inline constexpr const char* kBasicFragGlsl = R"(#version 460 core
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vWorldPos;

layout(binding = 1) uniform sampler2D uAlbedo;

layout(std140, binding = 0) uniform FrameUBO {
    mat4 uViewProjection;
    mat4 uModel;
    vec3 uCameraPos;
    float uTime;
};

out vec4 outColor;

void main() {
    vec3 n = normalize(vNormal);
    vec3 lightDir = normalize(vec3(0.4, 0.8, 0.2));
    float ndotl = max(dot(n, lightDir), 0.15);
    vec3 albedo = texture(uAlbedo, vTexCoord).rgb;
    outColor = vec4(albedo * ndotl, 1.0);
}
)";

inline constexpr const char* kPbrForwardFragGlsl = R"(#version 460 core
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vWorldPos;

layout(binding = 1) uniform sampler2D uAlbedo;
layout(binding = 2) uniform sampler2D uNormalMap;
layout(binding = 3) uniform sampler2D uMetallicRoughness;

layout(std140, binding = 0) uniform FrameUBO {
    mat4 uViewProjection;
    mat4 uModel;
    vec3 uCameraPos;
    float uTime;
    vec3 uSunDir;
    float uSunIntensity;
    vec3 uSunColor;
    float uExposure;
    vec3 uAmbient;
    float uPad;
};

layout(std140, binding = 1) uniform MaterialUBO {
    vec4 uTint;
    float uMetallic;
    float uRoughness;
    vec2 uPadMat;
};

out vec4 outColor;

const float PI = 3.14159265;

vec3 sampleNormal(vec3 n) {
    vec3 tangentNormal = texture(uNormalMap, vTexCoord).xyz * 2.0 - 1.0;
    if (length(tangentNormal) < 0.01) return normalize(n);
    vec3 N = normalize(n);
    vec3 up = abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 T = normalize(cross(up, N));
    vec3 B = cross(N, T);
    return normalize(mat3(T, B, N) * tangentNormal);
}

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = (NdotH * NdotH * (a2 - 1.0) + 1.0);
    return a2 / (PI * denom * denom);
}

float geometrySchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    return geometrySchlickGGX(max(dot(N, V), 0.0), roughness)
         * geometrySchlickGGX(max(dot(N, L), 0.0), roughness);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
    vec3 albedo = texture(uAlbedo, vTexCoord).rgb * uTint.rgb;
    vec3 N = sampleNormal(vNormal);
    vec3 mr = texture(uMetallicRoughness, vTexCoord).rgb;
    float roughness = max(max(mr.r, mr.g), 0.04) * uRoughness;
    float metallic = mr.b * uMetallic;

    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L = normalize(-uSunDir);
    vec3 H = normalize(V + L);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    float NDF = distributionGGX(N, H, roughness);
    float G = geometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    vec3 specular = (NDF * G * F) / max(4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0), 0.001);

    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    vec3 radiance = uSunColor * uSunIntensity;
    float NdotL = max(dot(N, L), 0.0);
    vec3 color = kD * albedo / PI * radiance * NdotL + specular * radiance * NdotL;
    color += albedo * uAmbient;
    color = vec3(1.0) - exp(-color * uExposure);
    outColor = vec4(color, 1.0);
}
)";

inline constexpr const char* kGBufferFragGlsl = R"(#version 460 core
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vWorldPos;

layout(binding = 1) uniform sampler2D uAlbedo;
layout(binding = 2) uniform sampler2D uNormalMap;
layout(binding = 3) uniform sampler2D uMetallicRoughness;

layout(std140, binding = 0) uniform FrameUBO {
    mat4 uViewProjection;
    mat4 uModel;
    vec3 uCameraPos;
    float uTime;
    vec3 uSunDir;
    float uSunIntensity;
    vec3 uSunColor;
    float uExposure;
    vec3 uAmbient;
    float uPad;
};

layout(std140, binding = 1) uniform MaterialUBO {
    vec4 uTint;
    float uMetallic;
    float uRoughness;
    vec2 uPadMat;
};

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outMaterial;

vec3 sampleNormal(vec3 n) {
    vec3 tangentNormal = texture(uNormalMap, vTexCoord).xyz * 2.0 - 1.0;
    if (length(tangentNormal) < 0.01) return normalize(n);
    vec3 N = normalize(n);
    vec3 up = abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 T = normalize(cross(up, N));
    vec3 B = cross(N, T);
    mat3 tbn = mat3(T, B, N);
    return normalize(tbn * tangentNormal);
}

void main() {
    vec3 albedo = texture(uAlbedo, vTexCoord).rgb * uTint.rgb;
    vec3 N = sampleNormal(vNormal);
    float roughness = texture(uMetallicRoughness, vTexCoord).g * uRoughness;
    float metallic = texture(uMetallicRoughness, vTexCoord).b * uMetallic;

    outAlbedo = vec4(albedo, 1.0);
    outNormal = vec4(N * 0.5 + 0.5, 1.0);
    outMaterial = vec4(roughness, metallic, 1.0, 1.0);
}
)";

inline constexpr const char* kDeferredLightVertGlsl = R"(#version 460 core
const vec2 positions[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));

out vec2 vUv;

void main() {
    vUv = positions[gl_VertexID] * 0.5 + 0.5;
    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
}
)";

inline constexpr const char* kDeferredLightFragGlsl = R"(#version 460 core
in vec2 vUv;

layout(binding = 0) uniform sampler2D uGAlbedo;
layout(binding = 1) uniform sampler2D uGNormal;
layout(binding = 2) uniform sampler2D uGMaterial;
layout(binding = 3) uniform sampler2D uDepth;

layout(std140, binding = 0) uniform LightUBO {
    vec3 uSunDir;
    float uSunIntensity;
    vec3 uSunColor;
    float uExposure;
    vec3 uAmbient;
    float uPad;
};

out vec4 outColor;

const float PI = 3.14159265;

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = (NdotH * NdotH * (a2 - 1.0) + 1.0);
    return a2 / (PI * denom * denom);
}

float geometrySchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float ggx1 = geometrySchlickGGX(max(dot(N, V), 0.0), roughness);
    float ggx2 = geometrySchlickGGX(max(dot(N, L), 0.0), roughness);
    return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
    vec3 albedo = texture(uGAlbedo, vUv).rgb;
    vec3 N = normalize(texture(uGNormal, vUv).xyz * 2.0 - 1.0);
    vec2 mat = texture(uGMaterial, vUv).rg;
    float roughness = max(mat.x, 0.04);
    float metallic = mat.y;

    vec3 V = vec3(0.0, 0.0, 1.0);
    vec3 L = normalize(-uSunDir);
    vec3 H = normalize(V + L);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    float NDF = distributionGGX(N, H, roughness);
    float G = geometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;

    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
    float NdotL = max(dot(N, L), 0.0);
    vec3 radiance = uSunColor * uSunIntensity;
    vec3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;
    vec3 color = Lo + albedo * uAmbient;
    color = vec3(1.0) - exp(-color * uExposure);
    outColor = vec4(color, 1.0);
}
)";

inline constexpr const char* kBasicVertHlsl = R"(struct VSInput {
    float3 position : POSITION;
    float3 normal   : NORMAL;
    float2 texCoord : TEXCOORD0;
};

cbuffer FrameUBO : register(b0) {
    float4x4 uViewProjection;
    float4x4 uModel;
    float3   uCameraPos;
    float    uTime;
};

struct VSOutput {
    float4 position : SV_POSITION;
    float3 normal   : NORMAL;
    float2 texCoord : TEXCOORD0;
    float3 worldPos : TEXCOORD1;
};

VSOutput main(VSInput input) {
    VSOutput output;
    float4 world = mul(uModel, float4(input.position, 1.0));
    output.worldPos = world.xyz;
    output.normal = mul((float3x3)uModel, input.normal);
    output.texCoord = input.texCoord;
    output.position = mul(uViewProjection, world);
    return output;
}
)";

inline constexpr const char* kBasicFragHlsl = R"(struct PSInput {
    float4 position : SV_POSITION;
    float3 normal   : NORMAL;
    float2 texCoord : TEXCOORD0;
    float3 worldPos : TEXCOORD1;
};

Texture2D uAlbedo : register(t0);
SamplerState uSampler : register(s0);

float4 main(PSInput input) : SV_TARGET {
    float3 n = normalize(input.normal);
    float3 lightDir = normalize(float3(0.4, 0.8, 0.2));
    float ndotl = max(dot(n, lightDir), 0.15);
    float3 albedo = uAlbedo.Sample(uSampler, input.texCoord).rgb;
    return float4(albedo * ndotl, 1.0);
}
)";

} // namespace engine::render::shaders
