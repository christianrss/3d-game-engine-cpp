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
