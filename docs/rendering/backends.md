# Backends Gráficos — Paridade e Trade-offs

## Resumo

| Recurso | D3D12 | Vulkan | OpenGL |
|---------|-------|--------|--------|
| Clear / Mesh básico | Sim | Sim | Sim |
| Deferred PBR | Sim | Sim | Sim |
| Ray tracing | DXR | VK_KHR | SSR + probes |
| Volumetric fog | Sim | Sim | Sim |
| MSAA | Sim | Sim | Sim |

## DirectX 12

- **Plataforma:** Windows
- **Shaders:** HLSL compilado com `D3DCompile`
- **RT:** `RayTracingPass` usa DXR quando `supported() == true`
- **Swapchain:** DXGI flip model

## Vulkan

- **Plataforma:** Windows, Linux
- **Loader:** volk + SDL_Vulkan surface
- **Shaders:** GLSL → SPIR-V (runtime ou offline)
- **RT:** extensão `VK_KHR_ray_tracing`

## OpenGL 4.6

- **Plataforma:** Windows, Linux
- **Loader:** GLAD via SDL `GetProcAddress`
- **RT:** **não disponível** — substituído por:
  - Screen-Space Reflections (SSR)
  - Reflection probes no capacete
  - Shadow maps cascaded

## Cores de debug (Fase 0)

Cada backend usa `backendIdentityColor()` para validar o caminho ativo no CI.

## Seleção em runtime

```bash
moon_ops vulkan
moon_ops d3d12
moon_ops opengl
```

Ou variável de ambiente `ENGINE_BACKEND`.
