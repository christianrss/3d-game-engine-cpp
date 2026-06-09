# RHI e Renderização PBR

## Abstração RHI

A interface `IDevice` ([`engine/render/rhi/device.hpp`](../../engine/render/rhi/device.hpp)) unifica três backends:

| Backend | API | Ray tracing |
|---------|-----|-------------|
| D3D12 | DirectX 12 | DXR |
| Vulkan | Vulkan 1.3 | VK_KHR_ray_tracing |
| OpenGL | OpenGL 4.6 | SSR + probes |

## Pipeline deferred (Fase 3)

O `DeferredRenderer` preenche um G-Buffer:

```
Geometry Pass → [Albedo | Normal | Material | Depth]
                      ↓
              Lighting Pass (Cook-Torrance BRDF)
                      ↓
              IBL (HDRI) + Sombras cascaded
                      ↓
              VFX + Post + Present
```

Arquivo: [`engine/render/passes/deferred_renderer.cpp`](../../engine/render/passes/deferred_renderer.cpp)

## Cook-Torrance BRDF (conceito)

A iluminação PBR combina:

- **Difusa** — Lambertiana modulada por metallic
- **Especular** — microfacet GGX + função Fresnel Schlick
- **Oclusão ambiental** — SSAO (futuro) + IBL

## Shaders

Fontes em [`engine/render/shaders/sources.hpp`](../../engine/render/shaders/sources.hpp):

- GLSL para OpenGL e Vulkan
- HLSL para D3D12 (compilado via `D3DCompile`)

## Assets glTF

Loader: [`engine/assets/gltf_loader.cpp`](../../engine/assets/gltf_loader.cpp)

Suporta:

- Posição, normal, UV
- Materiais metallic-roughness
- Referências a texturas externas

## Terreno lunar

Substitua o placeholder `assets/meshes/lunar_surface.gltf` por modelos NASA/Poly Haven 4K+ listados em `assets/manifest.json`.
