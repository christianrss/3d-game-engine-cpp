# Arquitetura da Lunar Engine

## Visão geral

A Lunar Engine é organizada em camadas independentes. Cada camada expõe interfaces pequenas e documentadas, para que você possa trocar implementações (por exemplo, o backend gráfico) sem reescrever o jogo.

```
┌─────────────────────────────────────┐
│  game/moon — Moon Ops (vertical)    │
├─────────────────────────────────────┤
│  engine/ecs, physics, animation     │
├─────────────────────────────────────┤
│  engine/render — RHI + backends     │
├─────────────────────────────────────┤
│  engine/platform — SDL3             │
├─────────────────────────────────────┤
│  engine/core — log, tempo, jobs     │
└─────────────────────────────────────┘
```

## Ciclo de vida (`Application`)

O ponto de entrada do jogo estende `engine::core::Application`:

1. **init** — cria janela SDL e dispositivo RHI
2. **update(dt)** — lógica de gameplay (física, input, IA)
3. **render** — grava comandos GPU e apresenta o frame
4. **shutdown** — libera recursos na ordem inversa

Arquivo de referência: [`engine/core/application.cpp`](../../engine/core/application.cpp)

## RHI — Render Hardware Interface

O RHI esconde DirectX 12, Vulkan e OpenGL atrás de um contrato único (`IDevice`):

| Interface        | Responsabilidade                          |
|------------------|-------------------------------------------|
| `IDevice`        | Fábrica de recursos, frame loop GPU       |
| `ISwapchain`     | Buffers de apresentação                   |
| `ICommandBuffer` | Gravação de comandos draw/clear           |
| `IBuffer`        | Vértices, índices, uniformes              |
| `ITexture`       | Imagens e render targets                  |
| `IPipeline`      | Estado de renderização + shaders          |

### Cores de identidade (Fase 0)

Cada backend limpa a tela com uma cor distinta para validar que o caminho correto está ativo:

- **D3D12** — azul escuro `(0.08, 0.10, 0.28)`
- **Vulkan** — vermelho escuro `(0.28, 0.08, 0.10)`
- **OpenGL** — verde escuro `(0.08, 0.24, 0.12)`

Definido em [`engine/render/rhi/types.hpp`](../../engine/render/rhi/types.hpp).

## Seleção de backend

```bash
# Variável de ambiente ou argumento CLI
moon_ops vulkan
moon_ops opengl
moon_ops d3d12   # somente Windows
```

## Próximos documentos

- [02-matematica.md](02-matematica.md) — vetores, matrizes, quaternions
- [03-rhi.md](03-rhi.md) — pipelines PBR e passes
- [04-fisica-orbital.md](04-fisica-orbital.md) — gravidade lunar e órbitas
