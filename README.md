# EAGE 0.1.9 — Asylum Cinematic Graphics

Gałąź `horror` zawiera projekt szpitala. Sam silnik ze sceną testową jest na `main`.

Na Windows x64 uruchom `build.bat` (Visual Studio 2022 lub 2026 z C++ Desktop, Windows SDK i aktualnym CMake), następnie `build/Release/EAGE.exe`.

CMake kopiuje zasoby i rozpakowuje model z `world.zip` do katalogu kompilacji. Pliki źródłowe pozostają bez zmian. Do ręcznej edycji modelu rozpakuj ZIP do `assets/asylum_v04/`. Lokalny model ma pierwszeństwo. Testy uruchom przez `ctest --test-dir build -C Release --output-on-failure`.

Sterowanie i opis grafiki zawiera [README_019_PL.txt](README_019_PL.txt).
