# Catálogo de Assets — Urban Slice (pré-aprovação)

**Status:** PENDENTE APROVAÇÃO — nenhum download foi executado.  
**Direção:** realismo urbano contemporâneo.  
**Excluídos por estilo:** Kenney City Kit, Quaternius, Poly Pizza low-poly, assets sci-fi/lunar do Moon Ops.

Legenda de compatibilidade com Lunar Engine:
- ✅ glTF 2.0/GLB, PBR, testado ou trivial
- ⚠️ Requer conversão (FBX→glTF) ou redução de polígonos
- ❌ Formato/licença incompatível

---

## A. Superfície e iluminação (CC0 — recomendado)

| # | Asset | Licença | URL | Polígonos | Compat. | Uso |
|---|-------|---------|-----|-----------|---------|-----|
| A1 | Asphalt 026B (PBR) | CC0 | https://ambientcg.com/view?id=Asphalt026B | N/A (textura 2K) | ✅ | Ruas, estacionamentos |
| A2 | Concrete Wall 005 (PBR) | CC0 | https://ambientcg.com/view?id=ConcreteWall005 | N/A (textura 2K) | ✅ | Calçadas, muros |
| A3 | Paving Stones 036 (PBR) | CC0 | https://ambientcg.com/view?id=PavingStones036 | N/A (textura 2K) | ✅ | Calçadas centrais |
| A4 | HDRI Urban Street 01 (dia) | CC0 | https://polyhaven.com/a/urban_street_01 | N/A | ✅ | Céu/IBL diurno |
| A5 | HDRI Night Street 01 (noite) | CC0 | https://polyhaven.com/a/night_street_01 | N/A | ✅ | Céu/IBL noturno |
| A6 | HDRI Clear Night Sky | CC0 | https://polyhaven.com/a/clear_night_sky | N/A | ✅ | Transição crepúsculo |

**Justificativa:** superfície e céu realistas sem modelo 3D inventado; apenas materiais fotográficos CC0.

---

## B. Veículo jogável (realista)

| # | Asset | Licença | URL | Polígonos | Compat. | Uso |
|---|-------|---------|-----|-----------|---------|-----|
| B1 | **Volkswagen Golf 2004 (photoscan)** | CC-BY 4.0 | https://sketchfab.com/3d-models/photoscanned-volkswagen-golf-c1b1133cdf2944d3a72a8f8e37eb5429 | ~78 700 tris / 39 800 verts | ⚠️ | Carro jogável + trânsito |
| B2 | Alternative: Dosch 3D Car Sample | CC-BY 4.0 | https://sketchfab.com/3d-models/dosch-3d-car-sample-44aad8c1961d4d79b702c9973594102f | ~444 800 tris | ⚠️ | Backup (muito denso) |

**Recomendação:** B1 — único realista com contagem viável para slice.  
**Obrigatório:** crédito ao autor (Spiicy) nos créditos do jogo.  
**Trabalho pós-download:** separar rodas no Blender, gerar LOD ~15k tris, exportar GLB.  
**Alternativa CC0:** não existe sedan realista CC0 verificado; Quaternius Car (~6k tris) é **rejeitado** (low-poly).

---

## C. Personagem jogável + pedestres (mesmo mesh)

| # | Asset | Licença | URL | Polígonos | Compat. | Uso |
|---|-------|---------|-----|-----------|---------|-----|
| C1 | **Realistic Casual Male** (rigged) | Royalty-Free* | https://www.cgtrader.com/3d-models/character/man/realistic-casual-male-3d-character-rigged-game-ready-adult-man | ~12 000–18 000 tris (est.) | ✅ glTF | Player + pedestres masculinos |
| C2 | **Realistic Human Female** (rigged) | Royalty-Free* | https://www.cgtrader.com/free-3d-models/character/woman/realistic-human-female-full-body | ~15 000 tris (est.) | ✅ GLB | Pedestres femininos (40% spawn) |
| C3 | Mixamo Y Bot + animações | Adobe Terms† | https://www.mixamo.com | ~8 000 tris | ⚠️ FBX→GLB | Fallback se C1/C2 falharem |

\* Royalty-Free CGTrader: uso comercial no jogo, **proibido redistribuir** arquivos fonte.  
† Mixamo: gratuito comercial, **proibido redistribuir** modelos; não é CC0.

**Recomendação:** C1 + C2 para variedade mantendo realismo semi-fotorrealista consistente.  
**Animações necessárias (Mixamo, mesmas rigs Humanoid):** Idle, Walking, Running — export FBX→GLB.  
**Rejeitados:** Kenney Animated Characters 3 (low-poly cartoon), OpenGameArt Low Poly Human.

---

## D. Arquitetura e props urbanos (realistas)

> **Nota honesta:** não existe pack CC0 de cidade realista modular equivalente a GTA. Opções realistas são CC-BY individuais ou modelos únicos.

| # | Asset | Licença | URL | Polígonos | Compat. | Uso |
|---|-------|---------|-----|-----------|---------|-----|
| D1 | Prédio hero (curadoria Sketchfab) | CC-BY 4.0 | *URL a definir na curadoria* | ~15k–40k tris | ⚠️ | Esquina principal |
| D2 | Bloco comercial (curadoria Sketchfab) | CC-BY 4.0 | *URL a definir na curadoria* | variável | ⚠️ | 4–6 fachadas |
| D3 | Street Light | CC0 | https://3dmodelscc0.itch.io/city-environment-pack | ~500 tris (est.) | ✅ | Iluminação rua |
| D4 | Traffic Light | CC0 | https://poly.pizza/m/Traffic-light-KayLousberg | ~800 tris | ❌ | **Rejeitado** (low-poly Kay Lousberg) |
| D4b | Traffic Signal (realistic) | CC-BY 4.0 | A selecionar no Sketchfab pós-busca curada | ~2 000 tris | ⚠️ | Semáforo |
| D5 | Dumpster / Bench / Hydrant | CC0 | https://3dmodelscc0.itch.io/city-environment-pack | ~200–2 000 cada | ⚠️ | Props (qualidade variável, validar in-engine) |

**Recomendação:** aprovar D3 + D5 imediatamente (CC0); sessão curada de 4 prédios CC-BY no Sketchfab antes do download (lista final com polígonos exatos após inspeção).  
**Rejeitados em bloco:** Kenney City Kit Commercial/Suburban, Quaternius Downtown MegaKit, Eclair GLB packs (todos low-poly).

---

## E. Áudio (CC0)

| # | Asset | Licença | URL | Polígonos | Compat. | Uso |
|---|-------|---------|-----|-----------|---------|-----|
| E1 | City traffic ambience | CC0 | https://opengameart.org/content/city-traffic-ambience | N/A | ✅ WAV | Ambiente |
| E2 | Footsteps concrete | CC0 | https://opengameart.org/content/footsteps | N/A | ✅ WAV | Passos player/ped |
| E3 | Car engine loop | CC0 | https://opengameart.org/content/car-engine-loop | N/A | ✅ WAV | Motor veículo |

---

## F. Dados abertos do mapa (não são meshes)

| # | Asset | Licença | URL | Polígonos | Compat. | Uso |
|---|-------|---------|-----|-----------|---------|-----|
| F1 | OpenStreetMap export (1 km²) | ODbL | https://www.openstreetmap.org/export | N/A (vetorial) | ✅ GeoJSON | Layout de ruas |
| F2 | SRTM 30m elevation | Public Domain | https://dwtkns.com/srtm30m/ | N/A (heightmap) | ✅ RAW/PNG | Elevação suave |

**Obrigatório:** atribuição © OpenStreetMap contributors no jogo e README.

---

## G. Resumo de aprovação solicitada

### Aprovar agora (CC0, baixo risco)
- [ ] A1–A6 — texturas e HDRIs
- [ ] D3, D5 — props CC0 (validar qualidade visual in-engine)
- [ ] E1–E3 — áudio
- [ ] F1–F2 — dados de mapa

### Aprovar com atribuição (CC-BY / Royalty-Free)
- [ ] B1 — Volkswagen Golf (carro principal)
- [ ] C1 + C2 — personagens realistas
- [ ] D1/D2/D4b — prédios e semáforo (lista final após curadoria Sketchfab)

### Rejeitados definitivamente
- Kenney City Kits (low-poly)
- Quaternius packs (low-poly/stylized)
- Assets Moon Ops / sci-fi
- Qualquer mesh procedural da engine (`createCube`, `createHostileDrone`, etc.)

---

## H. Estimativa de VRAM e draw calls (slice)

| Categoria | Instâncias | Tris aprox. |
|-----------|------------|-------------|
| Terreno 1 km² | 1 | 200 000 (grid 512) |
| Prédios hero | 6 | 150 000 |
| Carros (player + 10 NPC) | 11 | 165 000 (pós-LOD B1) |
| Pedestres | 25 | 400 000 |
| Props | 40 | 40 000 |
| **Total** | | **~955 000 tris** |

Aceitável para OpenGL 4.x com culling por distância (pedestres > 80 m → impostor ou hide).

---

## I. Perguntas para o diretor criativo

1. **B1 (Golf CC-BY)** é aceito como veículo principal, com crédito ao autor?
2. **C1/C2 (Royalty-Free)** são aceitos, sabendo que não são CC0?
3. **Prédios CC-BY** — prefere 4 prédios únicos realistas ou reduzir escopo visual do slice?
4. **Mapa** — usar recorte OSM real (ODbL) ou layout fictício baseado em grid com nomes genéricos?

**Após respostas → executar `tools/fetch_urban_assets.py` e iniciar Fase 1.**
