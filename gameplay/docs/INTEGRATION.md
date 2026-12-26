# Instrukcja integracji

## 1. Gałąź
```
git checkout -b feature/physics-controller origin/main     # nie commituj do main
```
Skopiuj zawartość `src/` pakietu do repozytorium, np. do `src/gameplay/` (zachowaj podkatalogi `physics/ animation/ ai/ shaders/` – nagłówki używają ścieżek względnych). `tests/`, `examples/`, `scripts/`, `CMakeLists.txt` można trzymać w `third_party`-owym podkatalogu i dołączyć przez `add_subdirectory`.

## 2. Zależności
- Windows x64, Visual Studio 2022 (MSVC, C++20), CMake ≥ 3.20.
- **Bullet 3.x** przez vcpkg: `vcpkg install bullet3:x64-windows`, potem `-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`. Wersja wskazana: najnowsza z vcpkg z linii 3.25 (nie sprawdzałem w środowisku, które wersje oferuje Twój baseline; ustal ją przez `vcpkg x-history bullet3` i przypnij w `vcpkg.json` jako `builtin-baseline` / `overrides`).
- Brak Bullet: `-DEAGE_WITH_BULLET=OFF` – wtedy `SimpleWorld` (tylko pudełka AABB; wystarczy do prototypu poziomu z pudełek).
- i7-920 (Nehalem): tylko SSE4.2, **bez AVX**. Nie ustawiaj `/arch:AVX*`. GTX 560: D3D11 feature level 11_0 – wystarczy dla `SkinnedVS.hlsl` (vs_5_0).

## 3. Zmiany w istniejących plikach (po stronie integratora)
1. `CMakeLists.txt` silnika: `add_subdirectory(<ścieżka>)` i `target_link_libraries(<exe> PRIVATE eage_gameplay eage_physics_bullet)`.
2. `main.cpp`: pętla gry – patrz punkt 4.
3. Render: sprawdź w aktualnym `main.cpp` konwencję osi i macierzy. Założenia modułu: **Y w górę, lewoskrętny układ DirectX, +Z „do przodu” dla yaw=0**, macierze row-major z wektorami wierszowymi. Jeśli forward jest inny, zmień **tylko** `MakeMoveDir()` i obliczenie `fwd/right` w `CameraTPP::Update`.
4. Skinning (opcjonalnie): nowy input layout z `SkinnedVertex.h`, `SkinnedVS.hlsl`, bufor stały b3 (64×64 B). Importer meshy/szkieletów/klipów **nie istnieje** – dane animacji budujesz ręcznie lub importerem, którego jeszcze nie ma (glTF/FBX). Nie zakładaj, że Blenderowy generator Gemini eksportuje szkielet.

## 4. Pętla gry (szkic, nie kompilowany – zależy od main.cpp)
```cpp
BulletWorld world;                       // albo SimpleWorld
// poziom: world.AddStaticBox(...) z uproszczonej geometrii (podłogi, ściany, schody)
InteractionSystem inter(world);  CharacterController player(world, {}, spawn);
CameraTPP cam;  FixedStepper stepper(1/60.f);

// każda klatka:
cam.AddLook(mouseDx * sens, mouseDy * sens);
stepper.Advance(frameDt, [&](float dt){
    CharacterInput in;
    in.moveDirWorld = MakeMoveDir(strafe, forward, cam.Yaw());
    in.run = shiftHeld;  in.crouchHeld = ctrlHeld;  in.jumpPressed = spacePressedThisFrame;
    player.Update(in, dt);   inter.Update(dt);   world.Step(dt);
    animDriver.Update(player.State());   animator.Tick(dt, distToCam, visible);
});
cam.Update(world, player.State().position, frameDt);
auto view = eage::bridge::ViewMatrixLH(cam.View());
```
Uwaga: zdarzenie `jumpPressed`/„E” ustaw w ticku fizyki, w którym je odczytano (nie gub zbocza przy kilku tickach na klatkę). Do interpolacji renderu użyj `stepper.Alpha()` i poprzedniej pozycji.

## 5. Kolizje z poziomu Gemini
Generator Blendera nie eksportuje kolizji. Potrzebny jest eksport uproszczonych brył (AABB: środek + połowy rozmiarów) dla podłóg/ścian/schodów oraz osobnych drzwi (zawias, kierunek zamknięty/otwarty, szerokość). Do ustalenia z Gemini; do tego czasu poziom można składać ręcznie z `AddStaticBox`. Siatki trójkątów (btBvhTriangleMeshShape) NIE są obsłużone.

## 6. Pierwsza weryfikacja na Windows (kolejność)
1. Zbuduj z `-DEAGE_WITH_BULLET=OFF`, uruchom `eage_tests` (powinno być 41/41).
2. Włącz Bullet; napraw ewentualne błędy kompilacji `BulletWorld.cpp` (nie był kompilowany z prawdziwymi nagłówkami).
3. Uruchom `eage_tests_bullet` – to sprawdza zgodność backendu z kontraktem. Szczególnie: semantyka normalnych i `fraction` w `convexSweepTest`, kierunek wypchnięcia w `ComputePenetration`, zachowanie przy kontakcie startowym (filtr w `SweepCallback`). Jeśli kontroler „klei się” do ścian lub nie schodzi ze schodów na Bullet, szukaj tu.
