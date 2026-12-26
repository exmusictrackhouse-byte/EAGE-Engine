# EAGE – Etap 1 (Claude): fizyka, postać TPP, kamera, interakcje, animacje, nawigacja NPC

Gałąź docelowa: `feature/physics-controller` (NIE `main`). Pakiet nie zawiera ani nie zmienia plików Gemini.

## Co jest w środku

| Zadanie | Gdzie | Status |
|---|---|---|
| 1. Integracja Bullet | `src/physics/BulletWorld.*`, `CMakeLists.txt`, `vcpkg.json` | **napisane, NIEskompilowane** |
| 2. Grawitacja i kolizje | `PhysicsWorld.h` (interfejs), `SimpleWorld.*` (backend referencyjny), Bullet | referencyjny: przetestowane; Bullet: nie |
| 3–4. Postać TPP: chód, bieg, kucanie, skok | `CharacterController.*` | przetestowane (SimpleWorld) |
| 5. Kamera TPP z kolizją | `CameraTPP.*` | przetestowane (SimpleWorld) |
| 6. Animacje szkieletowe | `src/animation/*`, `SkinnedVS.hlsl`, `SkinnedVertex.h` | logika przetestowana; shader i integracja z D3D11: nie |
| 7. Drzwi i przedmioty | `Interaction.*` | przetestowane (SimpleWorld) |
| 8. Schody | krok w `CharacterController` | przetestowane (SimpleWorld) |
| 9. Nawigacja NPC | `src/ai/*` | przetestowane (SimpleWorld) |
| 10. Optymalizacja | stały krok, LOD animacji, leniwe krawędzie nav | częściowo, patrz `docs/LIMITATIONS.md` |

Architektura: cała logika gry używa wyłącznie interfejsu `IPhysicsWorld`. Dzięki temu można ją było przetestować bez Bullet na backendzie `SimpleWorld` (AABB, dokładne zapytania kapsuły pionowej), a `BulletWorld` jest wymiennym backendem.

## Szybki start (bez CMake, bez Bullet)
`scripts/build_and_run_gcc.sh [sanitize]` – buduje testy i demo konsolowe (g++ ≥ 11, C++20).

Dokumenty: `docs/INTEGRATION.md` (kroki dla ChatGPT/Windows), `docs/API.md`, `docs/TEST_REPORT.md`, `docs/LIMITATIONS.md`, `CHANGES.md`.
