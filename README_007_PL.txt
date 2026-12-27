EAGE 0.0.7 – Horror Graphics / Asylum V0.4.2

Instalacja: rozpakuj do NOWEGO folderu, uruchom build.bat, potem build/Release/EAGE.exe.
Nie usuwaj działającej wersji 0.0.6. Visual Studio 2026 lub 2022, CMake i pakiet C++.

Sterowanie:
WASD – ruch, strzałki – rozglądanie, Shift – bieg, Ctrl – kucanie, Spacja – skok.
F – latarka kierunkowa (włącz/wyłącz).
F2 – kamera swobodna (Q/E wysokość); powrót resetuje pozycję gracza.
F3 – mgła włącz/wyłącz.
F4 – VSync włącz/wyłącz. Domyślnie włączony; wyłącz, aby sprawdzić FPS bez limitu synchronizacji.
F5 – HUD FPS włącz/wyłącz. Domyślnie widoczny w lewym górnym rogu.
Esc – wyjście.

Zmiany: nowe dwubiegowe schody i spoczniki; HUD mierzy rzeczywisty czas klatek;
latarka stożkowa, chłodniejsze oświetlenie, zmieniona mgła. Mapa: 31704 trójkąty, 8 grup materiałów.

Testy Linux: 41 testów gameplay + test wejścia + test schodów (piwnica -> trzecie piętro -> piwnica).
Import OBJ działa, wszystkie ścieżki PNG istnieją. Windows, kompilacja shaderów DX11, HUD i FPS GTX 560 nieprzetestowane.
Brak dynamicznych cieni (latarka nie sprawdza zasłonięcia przez ściany), brak streamingu sektorów,
backend Bullet wyłączony, nie podłączono modelu postaci, audio ani interakcji. To nadal wersja preview.
