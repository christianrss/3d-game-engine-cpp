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
out float vViewDepth;

void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPos = world.xyz;
    vNormal = mat3(uModel) * aNormal;
    vTexCoord = aTexCoord;
    vViewDepth = length(world.xyz - uCameraPos);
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
    tangentNormal.y = -tangentNormal.y;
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

inline constexpr const char* kPbrForwardShadowFragGlsl = R"(#version 460 core
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vWorldPos;
in float vViewDepth;

layout(binding = 1) uniform sampler2D uAlbedo;
layout(binding = 2) uniform sampler2D uNormalMap;
layout(binding = 3) uniform sampler2D uMetallicRoughness;
layout(binding = 4) uniform sampler2D uShadowMap0;
layout(binding = 5) uniform sampler2D uShadowMap1;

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
    float uEmissive;
    float uPadMat;
};

layout(std140, binding = 7) uniform ShadowUBO {
    mat4 uLightViewProj0;
    mat4 uLightViewProj1;
    vec4 uCascadeData;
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

float shadowAt(vec3 worldPos, mat4 lightVP, sampler2D map, float bias, float texel) {
    vec4 clip = lightVP * vec4(worldPos, 1.0);
    vec3 ndc = clip.xyz / clip.w;
    if (abs(ndc.x) > 1.0 || abs(ndc.y) > 1.0 || ndc.z < -1.0 || ndc.z > 1.0) return 1.0;
    vec2 uv = ndc.xy * 0.5 + 0.5;
    float current = ndc.z * 0.5 + 0.5;
    float lit = 0.0;
    lit += current - bias > texture(map, uv).r ? 0.0 : 1.0;
    lit += current - bias > texture(map, uv + vec2(texel, 0.0)).r ? 0.0 : 1.0;
    lit += current - bias > texture(map, uv + vec2(0.0, texel)).r ? 0.0 : 1.0;
    lit += current - bias > texture(map, uv + vec2(texel, texel)).r ? 0.0 : 1.0;
    return lit * 0.25;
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

    float shadow = 1.0;
    if (uCascadeData.z > 0.5) {
        if (vViewDepth < uCascadeData.x) {
            shadow = shadowAt(vWorldPos, uLightViewProj0, uShadowMap0, 0.002, uCascadeData.y);
        } else {
            shadow = shadowAt(vWorldPos, uLightViewProj1, uShadowMap1, 0.004, uCascadeData.y);
        }
    }
    shadow = max(shadow, 0.55);

    float hemi = mix(0.35, 1.0, clamp(N.y * 0.5 + 0.5, 0.0, 1.0));
    vec3 color = (kD * albedo / PI + specular) * radiance * NdotL * shadow;
    color += albedo * uAmbient * hemi;
    color += albedo * 0.08;
    color += uTint.rgb * uEmissive;

    if (uPad > 0.0) {
        float fogAmount = exp(-vViewDepth * uPad);
        vec3 fogColor = uAmbient * vec3(1.15, 1.1, 1.05);
        color = mix(fogColor, color, fogAmount);
    } else {
        float fogAmount = exp(-vViewDepth * 0.006);
        vec3 fogColor = vec3(0.015, 0.018, 0.04);
        color = mix(fogColor, color, fogAmount);
    }

    outColor = vec4(color, 1.0);
}
)";

inline constexpr const char* kShadowVertGlsl = R"(#version 460 core
layout(location = 0) in vec3 aPosition;

layout(std140, binding = 0) uniform ShadowDrawUBO {
    mat4 uLightViewProj;
    mat4 uModel;
};

void main() {
    gl_Position = uLightViewProj * uModel * vec4(aPosition, 1.0);
}
)";

inline constexpr const char* kShadowFragGlsl = R"(#version 460 core
void main() {}
)";

inline constexpr const char* kSkyVertGlsl = R"(#version 460 core
layout(location = 0) in vec3 aPosition;

layout(std140, binding = 1) uniform SkyUBO {
    mat4 uViewProjection;
    vec3 uCameraPos;
    float uTime;
    vec3 uSunDir;
    float uBlendNight;
};

out vec3 vDir;

void main() {
    vec3 worldPos = aPosition + uCameraPos;
    vDir = normalize(aPosition);
    vec4 clip = uViewProjection * vec4(worldPos, 1.0);
    gl_Position = clip.xyww;
}
)";

inline constexpr const char* kSkyFragGlsl = R"(#version 460 core
in vec3 vDir;

layout(binding = 0) uniform sampler2D uHdrSky;

layout(std140, binding = 1) uniform SkyUBO {
    mat4 uViewProjection;
    vec3 uCameraPos;
    float uTime;
    vec3 uSunDir;
    float uBlendNight;
};

out vec4 outColor;

float hash(vec3 p) {
    return fract(sin(dot(p, vec3(12.9898, 78.233, 45.164))) * 43758.5453);
}

void main() {
    vec3 dir = normalize(vDir);
    float elev = dir.y * 0.5 + 0.5;

    vec3 col = mix(vec3(0.008, 0.01, 0.03), vec3(0.04, 0.05, 0.11), pow(elev, 0.7));
    float horizon = pow(1.0 - abs(dir.y), 6.0);
    col += vec3(0.06, 0.07, 0.12) * horizon;

    float stars = step(0.997, hash(floor(dir * 680.0)));
    col += stars * vec3(1.4, 1.45, 1.6) * (0.55 + 0.45 * hash(dir * 37.0));

    vec3 earthDir = normalize(vec3(0.35, 0.55, -0.25));
    float earthDisk = smoothstep(0.990, 0.999, dot(dir, earthDir));
    col += vec3(0.4, 0.6, 1.2) * earthDisk * 5.0;
    col += vec3(0.9, 1.0, 1.4) * earthDisk * earthDisk * 8.0;

    vec2 uv = vec2(atan(dir.z, dir.x) / (2.0 * 3.14159265) + 0.5,
                   0.5 - asin(clamp(dir.y, -1.0, 1.0)) / 3.14159265);
    if (textureSize(uHdrSky, 0).x > 4) {
        vec3 hdr = texture(uHdrSky, uv).rgb;
        col = mix(col, hdr * 2.0, 0.25);
    }

    outColor = vec4(col, 1.0);
}
)";

inline constexpr const char* kUrbanSkyFragGlsl = R"(#version 460 core
in vec3 vDir;

layout(std140, binding = 1) uniform SkyUBO {
    mat4 uViewProjection;
    vec3 uCameraPos;
    float uTime;
    vec3 uSunDir;
    float uBlendNight;
};

out vec4 outColor;

float hash(vec3 p) {
    return fract(sin(dot(p, vec3(12.9898, 78.233, 45.164))) * 43758.5453);
}

void main() {
    vec3 dir = normalize(vDir);
    float elev = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);

    vec3 dayLow = vec3(0.58, 0.68, 0.82);
    vec3 dayHigh = vec3(0.20, 0.42, 0.78);
    vec3 nightLow = vec3(0.06, 0.08, 0.14);
    vec3 nightHigh = vec3(0.02, 0.03, 0.08);

    vec3 col = mix(mix(dayLow, dayHigh, pow(elev, 0.55)),
                   mix(nightLow, nightHigh, pow(elev, 0.5)), uBlendNight);

    float haze = pow(1.0 - abs(dir.y), 5.0);
    col = mix(col, vec3(0.72, 0.76, 0.82), haze * 0.4 * (1.0 - uBlendNight * 0.7));

    vec3 sunDir = normalize(-uSunDir);
    float sunDot = max(dot(dir, sunDir), 0.0);
    float sunDisc = pow(sunDot, 900.0);
    float sunGlow = pow(sunDot, 16.0) * 0.18;
    vec3 sunCol = vec3(1.0, 0.94, 0.82);
    float dayLight = 1.0 - uBlendNight;
    col += sunCol * sunDisc * 10.0 * dayLight;
    col += sunCol * sunGlow * dayLight;

    float stars = step(0.9988, hash(floor(dir * 520.0)));
    col += stars * vec3(0.75, 0.8, 1.0) * uBlendNight * 0.5;

    outColor = vec4(col, 1.0);
}
)";

inline constexpr const char* kPostVertGlsl = R"(#version 460 core
const vec2 positions[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
out vec2 vUv;
void main() {
    vUv = positions[gl_VertexID] * 0.5 + 0.5;
    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
}
)";

inline constexpr const char* kBloomExtractFragGlsl = R"(#version 460 core
in vec2 vUv;
layout(binding = 0) uniform sampler2D uScene;
layout(std140, binding = 2) uniform PostUBO { float uThreshold; float uIntensity; vec2 uPad; };
out vec4 outColor;
void main() {
    vec3 c = texture(uScene, vUv).rgb;
    float br = max(c.r, max(c.g, c.b));
    float contrib = max(br - uThreshold, 0.0);
    outColor = vec4(c * contrib * uIntensity, 1.0);
}
)";

inline constexpr const char* kBloomBlurFragGlsl = R"(#version 460 core
in vec2 vUv;
layout(binding = 0) uniform sampler2D uInput;
layout(std140, binding = 2) uniform BlurUBO { vec2 uDirection; vec2 uPad; };
out vec4 outColor;
void main() {
    vec2 off = uDirection;
    vec3 sum = texture(uInput, vUv).rgb * 0.227027;
    sum += texture(uInput, vUv + off * 1.0).rgb * 0.1945946;
    sum += texture(uInput, vUv - off * 1.0).rgb * 0.1945946;
    sum += texture(uInput, vUv + off * 2.0).rgb * 0.1216216;
    sum += texture(uInput, vUv - off * 2.0).rgb * 0.1216216;
    sum += texture(uInput, vUv + off * 3.0).rgb * 0.054054;
    sum += texture(uInput, vUv - off * 3.0).rgb * 0.054054;
    outColor = vec4(sum, 1.0);
}
)";

inline constexpr const char* kPostCompositeFragGlsl = R"(#version 460 core
in vec2 vUv;
layout(binding = 0) uniform sampler2D uScene;
layout(binding = 1) uniform sampler2D uBloom;
layout(std140, binding = 2) uniform PostUBO { float uExposure; float uBloomMix; vec2 uPad; };
out vec4 outColor;
void main() {
    vec3 scene = texture(uScene, vUv).rgb;
    vec3 bloom = texture(uBloom, vUv).rgb;
    vec3 color = scene + bloom * uBloomMix;
    color *= uExposure;
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));
    outColor = vec4(color, 1.0);
}
)";

inline constexpr const char* kLaserBeamVertGlsl = R"(#version 460 core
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

layout(std140, binding = 1) uniform MaterialUBO {
    vec4 uTint;
    float uMetallic;
    float uRoughness;
    vec2 uPadMat;
};

out vec3 vWorldPos;
out float vAlong;

void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPos = world.xyz;
    vAlong = aPosition.z;
    gl_Position = uViewProjection * world;
}
)";

inline constexpr const char* kLaserBeamFragGlsl = R"(#version 460 core
in vec3 vWorldPos;
in float vAlong;

layout(std140, binding = 1) uniform MaterialUBO {
    vec4 uTint;
    float uMetallic;
    float uRoughness;
    vec2 uPadMat;
};

out vec4 outColor;

void main() {
    float core = exp(-abs(vAlong - 1.2) * 1.8);
    float pulse = 0.85 + 0.15 * sin(vWorldPos.x * 40.0 + vWorldPos.z * 20.0);
    vec3 col = uTint.rgb * (2.5 + core * 4.0) * pulse;
    float alpha = clamp(core * 1.2 + 0.35, 0.0, 1.0);
    outColor = vec4(col, alpha);
}
)";

inline constexpr const char* kParticleVertGlsl = R"(#version 460 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in float aSize;
layout(location = 2) in vec4 aColor;

layout(std140, binding = 0) uniform ParticleUBO {
    mat4 uViewProjection;
    vec3 uCameraPos;
    float uPad;
};

out vec4 vColor;

void main() {
    gl_Position = uViewProjection * vec4(aPosition, 1.0);
    gl_PointSize = max(aSize * 64.0, 2.0);
    vColor = aColor;
}
)";

inline constexpr const char* kParticleFragGlsl = R"(#version 460 core
in vec4 vColor;
out vec4 outColor;
void main() {
    vec2 c = gl_PointCoord - vec2(0.5);
    if (dot(c, c) > 0.25) discard;
    outColor = vColor;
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
    tangentNormal.y = -tangentNormal.y;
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
