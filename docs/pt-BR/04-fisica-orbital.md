# Física e Mecânica Orbital

## Gravidade lunar

A Lua tem gravidade **1,62 m/s²** (≈ 1/6 da Terra):

```cpp
constexpr float kLunarGravity = 1.62f;
```

Definido em [`engine/math/orbital.hpp`](../../engine/math/orbital.hpp).

O `PhysicsWorld` configura Jolt com essa gravidade:

```cpp
physics.setGravity({0.0f, -math::kLunarGravity, 0.0f});
```

### Efeitos no gameplay

| Ação | Terra (~9,81 m/s²) | Lua (1,62 m/s²) |
|------|-------------------|-----------------|
| Pulo | ~1,5 m | ~8 m |
| Sprint | 5 m/s | 5 m/s (igual; menos atrito) |
| Queda | Rápida | Lenta, tempo para corrigir |

O `CharacterControllerComponent` usa `jumpSpeed` recalibrado para a Lua.

## Jolt Physics

Wrapper: [`engine/physics/physics_world.cpp`](../../engine/physics/physics_world.cpp)

- **Capsule** — jogador FPS
- **Box** — superfície lunar estática
- **Impulse** — pulo e propulsão

## Órbitas Keplerianas

Simplificação de dois corpos em [`engine/math/orbital.cpp`](../../engine/math/orbital.cpp):

1. Anomalia média `M = M₀ + n·t`
2. Resolver `E - e·sin(E) = M` (Newton iterativo)
3. Posição orbital `(a·(cos E - e), a·√(1-e²)·sin E)`

`OrbitalSystem` atualiza `TransformComponent` de corpos como a Terra vista do céu lunar.

## Veículos

`VehicleSystem`:

- **E** — entrar/sair do lander
- **W/S** — thrust / reverso
- **A/D** — torque de atitude
- Combustível limitado; emite partículas de exhaust

## Projéteis

Balísticos com gravidade lunar em `ProjectileSystem`:

```
v(t+dt) = v(t) + (0, -g_lunar, 0)·dt
p(t+dt) = p(t) + v·dt
```
