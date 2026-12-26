# Raport z testów (faktycznie wykonane)

Środowisko: Ubuntu 24.04, g++ 13.3, C++20. Backend: **SimpleWorld** (AABB). Bullet, CMake, MSVC, D3D11, HLSL: **nie uruchamiane**.

| Przebieg | Wynik |
|---|---|
| `g++ -O2 -Wall -Wextra`, 41 testów | 41/41 zaliczone, 0 ostrzeżeń |
| `g++ -O1 -fsanitize=address,undefined`, 41 testów | 41/41 zaliczone, brak błędów ASan/UBSan |
| `examples/console_demo.cpp` | uruchomione: klucz podniesiony, drzwi otwarte, postać przeszła |
| `BulletWorld.cpp` | tylko kontrola składni na ręcznych atrapach API (nie weryfikuje prawdziwego Bullet) |
| `tests/test_bullet.cpp` | **nie skompilowany, nie uruchomiony** |

## Zakres testów (41)
Zapytania: sweep kapsuły, raycast. Postać: stanie na podłodze, lądowanie, prędkości chód/bieg/kucanie, brak przenikania ściany przy biegu, ślizg po ścianie, narożnik bez tunelowania, wchodzenie i schodzenie po schodach (10×0.2 m), blokada zbyt wysokiego stopnia (0.6 m), wysokość skoku, coyote time, kucanie pod niskim sufitem, wstawanie, brak skoku w kucaniu, **niezależność od FPS (30/60/144/23.7 FPS → identyczny stan po 300 krokach)**. Kamera: brak przenikania ściany, płynny powrót, limit pitch, podłoga. Drzwi: zamknięte blokują / otwarte przepuszczają, znak kąta, zamek i klucz, podnoszenie przedmiotu, brak zgniatania postaci w progu, promień zasłonięty ścianą. Dynamika: pudełko spada i spoczywa. Animacje: poza bindowa = identyczność, poprawność skinningu, pętla/clamp, najkrótszy łuk, crossfade, blend 1D, klip nieloopowany, LOD (czas płynie tak samo), mapowanie stanów postaci. Nawigacja: ścieżka przez przejście, brak ścieżki, drzwi zamknięte/otwarte bez przebudowy, schody na wyższy poziom, NPC dochodzi do celu (ściana + schody), NoPath.

## Pomiar orientacyjny (maszyna testowa, NIE i7-920)
NavGrid::Build ≈ 15 ms (2696 węzłów), FindPath ≈ 5 ms (785 ekspansji), CharacterController::Update ≈ 6 µs/tick (-O2, SimpleWorld ~160 brył). Z Bullet i na Nehalem wartości będą inne; wymagają pomiaru.

## Błędy znalezione i naprawione podczas testów
Wtaczanie się na krawędź stopnia traktowane jak ściana; schodzenie ze schodów gubiło grunt (pionowa krawędź wyższego stopnia) – dodano wąską sondę gruntu; siatka nawigacji odrzucała węzły na schodach i przy drzwiach – prześwit liczony od `stepHeight`, osobne maski węzłów i krawędzi.
