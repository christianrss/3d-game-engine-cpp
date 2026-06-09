# Lunar Engine (3d-game-engine-cpp)

Game engine C++20 cross-platform com backends **DirectX 12**, **Vulkan** e **OpenGL**, documentação didática em português e primeiro título: **Moon Ops** (FPS na Lua).

## Requisitos

- CMake 3.25+
- Ninja (recomendado)
- [vcpkg](https://vcpkg.io/) com `VCPKG_ROOT` configurado
- Windows 10+ ou Linux com drivers gráficos atualizados

## Build rápido

```bash
# Vulkan (padrão)
cmake --preset windows-vulkan
cmake --build build/windows-vulkan

# DirectX 12 (somente Windows)
cmake --preset windows-d3d12
cmake --build build/windows-d3d12

# OpenGL
cmake --preset windows-opengl
cmake --build build/windows-opengl
```

## Executar

```bash
./build/windows-vulkan/moon_ops.exe vulkan
./build/windows-d3d12/moon_ops.exe d3d12
./build/windows-opengl/moon_ops.exe opengl
```

Cada backend exibe uma cor de fundo distinta (milestone Fase 0).

## Documentação

- [Arquitetura (pt-BR)](docs/pt-BR/01-arquitetura.md)
- [Matemática (pt-BR)](docs/pt-BR/02-matematica.md)
- [RHI e renderização (pt-BR)](docs/pt-BR/03-rhi.md)
- [Física orbital (pt-BR)](docs/pt-BR/04-fisica-orbital.md)
- [Backends gráficos](docs/rendering/backends.md)

## Licença

MIT — ver [LICENSE](LICENSE).
