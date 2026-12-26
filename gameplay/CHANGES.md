# Lista zmian

## Istniejące pliki (repozytorium i pakiet Gemini)
**Brak modyfikacji.** Nie miałem dostępu do `main.cpp` ani `CMakeLists.txt` silnika (nie ma ich w pakiecie startowym, a środowisko nie ma sieci), więc nie wiem, jak wyglądają. Zmiany, które trzeba w nich wykonać (zadanie dla integratora), opisuje `docs/INTEGRATION.md`, sekcja 3.

## Nowe pliki
- `src/physics/`: `MathTypes.h`, `PhysicsWorld.h` (+`FixedStepper`), `SimpleWorld.*`, `BulletWorld.*`, `CharacterController.*`, `CameraTPP.*`, `Interaction.*`, `EngineBridge.h`
- `src/animation/`: `Skeleton.*`, `Animator.*`, `CharacterAnimDriver.*`, `SkinnedVertex.h`
- `src/shaders/SkinnedVS.hlsl`
- `src/ai/`: `NavGrid.*`, `NpcAgent.*`
- `tests/`, `examples/console_demo.cpp`, `scripts/build_and_run_gcc.sh`, `CMakeLists.txt`, `vcpkg.json`, `docs/`
