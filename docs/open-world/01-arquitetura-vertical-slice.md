# Arquitetura — Vertical Slice Urbano (GTA-style)

**Projeto:** Urban Slice  
**Engine base:** Lunar Engine (`engine/`)  
**Jogo:** `game/urban/` (novo target, separado de Moon Ops)  
**Escopo aprovado:** 1 personagem, 1 carro, 1 km², trânsito básico, pedestres básicos, ciclo dia/noite  
**Direção artística:** realismo urbano contemporâneo — sem cartoon, low-poly ou sci-fi  

---

## 1. Decisões técnicas (justificativas)

| Decisão | Escolha | Por quê |
|---------|---------|---------|
| Base de código | Reutilizar Lunar Engine | Já possui ECS, Jolt, glTF PBR, áudio, Lua, RHI multi-backend |
| Novo jogo isolado | `game/urban/` | Moon Ops é sci-fi lunar; misturar quebraria direção artística e escopo |
| Backend gráfico | OpenGL (dev) / Vulkan (release) | OpenGL validado na máquina do projeto; Vulkan para escala futura |
| Formato de assets | glTF 2.0 / GLB | Loader existente (`gltf_loader.cpp`), PBR, animações embutidas |
| Mapa 1 km² | Dados abertos + colisão estática | OSM (vias) + SRTM (elevação) são dados reais, não modelos inventados |
| Prédios/props | Apenas meshes de terceiros | Regra do projeto: zero geração procedural de modelos 3D |
| Física veicular | Jolt `VehicleConstraint` | Já integrado; extensão natural vs. lander espacial atual |
| Personagem | Jolt `CharacterVirtual` | Substitui o hack de velocidade linear do Moon Ops; padrão produção |
| IA trânsito/ped | FSM + waypoints (sem navmesh) | Navmesh é fase 2; waypoints bastam para vertical slice |
| Dia/noite | HDRIs CC0 + sol dinâmico | Reutiliza `sky_renderer`; sem gerar sky procedural |
| World Streaming | Módulo stub (1 chunk) | 1 km² cabe em memória; API preparada para chunks futuros |
| Save System | Módulo stub (serialização mínima) | Fora do gameplay crítico do slice; interface definida agora |

---

## 2. Estrutura modular

```
┌─────────────────────────────────────────────────────────────┐
│  game/urban          — UrbanSliceGame, scene, missions      │
├─────────────────────────────────────────────────────────────┤
│  engine/world        — WorldStreaming, Chunk, OSM import    │
│  engine/vehicles     — WheelVehicle, enter/exit, input      │
│  engine/ai           — TrafficDirector, PedestrianBrain     │
│  engine/save         — SaveSystem, serializers              │
│  engine/animation    — Skeletal playback (glTF clips)       │
│  engine/ecs          — Components + systems (existente)     │
│  engine/physics      — PhysicsWorld + CharacterVirtual      │
│  engine/render       — TimeOfDay, SceneRenderer (existente) │
│  engine/audio        — AudioSystem (existente)              │
│  engine/ui           — HUD urbano (velocímetro, relógio)    │
│  engine/core         — Log, Time, Jobs (existente)          │
└─────────────────────────────────────────────────────────────┘
```

### 2.1 Core (`engine/core/`)
Sem alterações estruturais. `Application` continua o ciclo init → update → render → shutdown.

### 2.2 Rendering (`engine/render/`)
**Existente:** RHI, deferred/forward, shadows, post-process, `MeshCache`, `SkyRenderer`.  
**Novo:**
- `TimeOfDaySystem` — normaliza tempo 0–24h, interpola HDRIs dia/noite, atualiza `LightUBO`
- `InstancedDrawList` — reutilizar meshes de carro/ped para trânsito (mesmo asset, transforms diferentes)

### 2.3 Physics (`engine/physics/`)
**Existente:** corpos capsule/box, raycast, step.  
**Novo:**
- `CharacterVirtual` para jogador e pedestres
- `VehicleConstraint` + raycast suspensão para carro jogável e NPCs
- `StaticCompound` para colisão de quarteirão (merged mesh ou boxes por prédio)

### 2.4 AI (`engine/ai/`) — novo módulo
```
TrafficDirector
  ├── spawn pool de veículos NPC (mesmo glTF do player car)
  ├── waypoints por lane (importados do OSM)
  └── FSM: Cruise → StopAtLight → Despawn

PedestrianBrain
  ├── spawn em sidewalk nodes
  ├── FSM: Walk → Idle → Walk
  └── colisão simples com CharacterVirtual
```
Sem pathfinding global no slice. Sem polícia, missões, economia.

### 2.5 Vehicles (`engine/vehicles/`) — novo módulo
- `DrivableVehicleComponent` — motor, freio, direção, marchas simplificadas
- `VehicleCamera` — terceira pessoa chase cam
- `EnterExitSystem` — proximidade + tecla, troca Character ↔ Vehicle possession

### 2.6 Animation (`engine/animation/`)
**Existente:** offsets procedurais de viewmodel (Moon Ops).  
**Novo:** playback de clips glTF (`walk`, `idle`, `run`) via `tinygltf` animation channels → skinning CPU ou GPU (fase 1: CPU para validar).

### 2.7 UI (`engine/ui/`)
HUD mínimo: velocidade, hora do dia, prompt interação. ImGui como no Moon Ops.

### 2.8 Audio (`engine/audio/`)
Sons CC0: motor, passos, ambiente urbano. `playSoundFile` existente.

### 2.9 World Streaming (`engine/world/`) — novo módulo
```cpp
struct WorldChunk {
    uint32_t id;
    AABB bounds;
    StaticCollisionMesh collision;
    std::vector<EntityId> props;
};

class WorldStreaming {
    WorldChunk m_activeChunk;  // slice: apenas 1
    // API futura: loadChunk(ix, iz), unloadChunk(...)
};
```
Import pipeline:
1. `tools/import_osm.py` — extrai vias/sidewalks de GeoJSON OSM
2. `tools/import_elevation.py` — SRTM → heightmap RAW
3. Colisão: extrude prédios como boxes a partir de footprints OSM **ou** AABB por mesh colocado manualmente em `urban_scene.json`

### 2.10 Save System (`engine/save/`) — novo módulo (stub)
```cpp
struct SaveSnapshot {
    float timeOfDay;
    Transform player;
    std::vector<VehicleState> vehicles;
};
bool saveToFile(const SaveSnapshot&, const std::string& path);
```
Implementação completa fica pós-slice; interface definida para não acoplar gameplay.

---

## 3. ECS — entidades do vertical slice

| Entidade | Componentes principais |
|----------|------------------------|
| Player (a pé) | `Transform`, `CharacterVirtual`, `SkeletalMesh`, `CameraTarget` |
| Player car | `Transform`, `DrivableVehicle`, `SkeletalMesh` (opcional) |
| Traffic car | `Transform`, `NpcVehicle`, `TrafficAgent` |
| Pedestrian | `Transform`, `CharacterVirtual`, `SkeletalMesh`, `PedestrianAgent` |
| Building prop | `Transform`, `StaticMesh`, `ColliderStatic` |
| Street prop | `Transform`, `StaticMesh` (poste, semáforo) |
| Sun | `DirectionalLight` (controlado por `TimeOfDaySystem`) |

---

## 4. Pipeline de assets (sem download automático)

```
docs/open-world/02-catalogo-assets.md   ← aprovação humana obrigatória
assets/manifest_urban.json              ← URLs, licenças, hashes
tools/fetch_urban_assets.py             ← só executa após aprovação
assets/urban/                           ← destino final
```

Regras:
- Nenhum `createCube` / `createHostileDrone` / mesh procedural no `game/urban`
- `MeshCache` urbano: falha explícita se asset ausente (sem fallback checker)
- Licença verificada manualmente antes do download

---

## 5. Fases de implementação (sequenciais)

| Fase | Entrega | Dependência |
|------|---------|-------------|
| **0** | Arquitetura + catálogo aprovado | — |
| **1** | Terreno 1 km², vias OSM, colisão, câmera livre | Assets de superfície (CC0) |
| **2** | Personagem a pé + animações walk/idle | Asset personagem aprovado |
| **3** | 1 carro dirigível + enter/exit | Asset veículo aprovado |
| **4** | 8–12 carros NPC + semáforos simples | Mesmo asset veículo |
| **5** | 20–30 pedestres + animações | Mesmo asset personagem |
| **6** | Ciclo dia/noite 10 min = 24h | HDRIs CC0 |

**Fora do slice (requer aprovação explícita):** polícia, armas, interior de prédios, multiplayer, streaming multi-chunk, economia, rádio, celular, mapa completo > 1 km².

---

## 6. Mapa 1 km² — layout proposto

```
     N
     ↑
  ┌────── 1000 m ──────┐
  │  Área residencial   │
  │  ┌───┐    ┌───┐    │
  │  │ B │ ═══│ B │    │  ═══ = arteriais OSM
  │  └───┘    └───┘    │
  │       ║            │
  │   Centro comercial ║
  │       ║            │
  │  ┌───┐ ═══ ┌───┐   │
  │  │ B │     │ B │   │
  └────────────────────┘
        1000 m
```

- Origem OSM: recorte exportado (ex.: bairro real CC-BY-SA dados, não modelos)
- 4–8 prédios hero (meshes realistas individuais)
- Restante: instâncias de 2–3 variações aprovadas

---

## 7. Riscos e mitigação

| Risco | Impacto | Mitigação |
|-------|---------|-----------|
| Poucos prédios CC0 realistas | Visual inconsistente | Curadoria estrita; preferir CC-BY com créditos |
| Personagem CC0 realista raro | Bloqueio fase 2 | Mixamo/Adobe como fallback documentado (Royalty-Free) |
| VW Golf 78k tris | FPS baixo | LOD manual ou simplificação no Blender (derivado permitido) |
| Animação glTF | Engine só tem viewmodel offset | Implementar skinning antes da fase 2 |
| Jolt VehicleConstraint | Curva de aprendizado | Protótipo isolado em `tests/vehicle/` |

---

## 8. Critérios de aceite do vertical slice

- [ ] Caminhar 500 m sem fallthrough no terreno
- [ ] Entrar/sair do carro e dirigir 60 s sem instabilidade física
- [ ] ≥ 8 veículos NPC em loop sem colisão catastrófica
- [ ] ≥ 20 pedestres em calçadas
- [ ] Ciclo completo dia→noite→dia em ≤ 15 min
- [ ] Todos os meshes visíveis são de `assets/urban/` com licença documentada
- [ ] Zero meshes procedurais no log (`MeshCache: procedural` = falha)

---

## 9. Próximo passo

**Aguardar aprovação de** `docs/open-world/02-catalogo-assets.md` **antes de qualquer download ou código de gameplay.**
