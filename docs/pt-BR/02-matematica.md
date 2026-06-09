# Matemática da Lunar Engine

## Convenções

| Tópico | Convenção |
|--------|-----------|
| Sistema de coordenadas | Mão direita, **Y para cima** |
| Matrizes | **Coluna-major** (padrão OpenGL/Vulkan) |
| Ângulos | **Radianos** internamente |
| Unidades | **Metros** e **segundos** (SI) |

## Vetores (`Vec2`, `Vec3`, `Vec4`)

Wrappers sobre `glm` em [`engine/math/types.hpp`](../../engine/math/types.hpp).

```cpp
Vec3 up{0.0f, 1.0f, 0.0f};
Vec3 forward = normalize(target - eye);
```

## Transform

Um `Transform` combina **posição**, **rotação (quaternion)** e **escala**:

```
M_world = T(position) * R(rotation) * S(scale)
```

Arquivo: [`engine/math/transform.cpp`](../../engine/math/transform.cpp)

### Por que quaternion?

Evita gimbal lock da câmera FPS. A câmera acumula `yaw` (eixo Y) e `pitch` (eixo X local), depois reconstrói o `forward`.

## Câmera FPS

```
        Y (pitch)
        |
        |  /
        | /
        |/____ X (yaw no plano XZ)
```

- **Yaw** — rotação horizontal (olhar esquerda/direita)
- **Pitch** — rotação vertical (olhar cima/baixo), limitado a ±89°

```cpp
camera.rotate(mouseDeltaX * sensitivity, -mouseDeltaY * sensitivity);
Mat4 vp = camera.viewProjection(aspect);
```

## Projeção perspectiva

```cpp
Mat4 P = glm::perspective(fovY, aspect, near, far);
```

- `fovY` — campo de visão vertical em radianos
- `near` / `far` — planos de corte (na Lua usamos `far` grande para ver Terra no céu)

## Órbitas (preview)

Órbitas Keplerianas simplificadas em [`engine/math/orbital.cpp`](../../engine/math/orbital.cpp). Detalhes em [04-fisica-orbital.md](04-fisica-orbital.md).
