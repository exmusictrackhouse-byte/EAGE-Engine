# EAGE Engine 0.2.0 — MFC Garage Prototype

ExmusicGames · Windows x64 · Direct3D 11 · C++20

Pierwszy prototyp garażu **My Frozen Car**: chodzenie FPP, kolizje, wybieranie
części celownikiem, podnoszenie, montaż 24 elementów R6 diesel, mocowania,
diagnostyka rozruchu oraz zapis postępu. To następny etap po bazie EAGE 0.1.9.

## Uruchomienie

Gotowy pakiet Windows jest publikowany jako artefakt **EAGE-0.2.0-MFC-Windows-x64**
po pomyślnym wykonaniu workflow `EAGE build and MFC checks` w zakładce Actions.
Rozpakuj cały pakiet i uruchom `EAGE.exe`. Zachowaj katalogi `shaders` i `assets`
obok programu. Wymagana karta zgodna z Direct3D 11.

Ze źródeł: Visual Studio z narzędziami Desktop C++, Windows SDK i CMake 3.20+.
Uruchom `build.bat`, a następnie `build/Release/EAGE.exe`.
Nie używamy instrukcji AVX/AVX2, aby zachować bazową zgodność z i7-920.

## Sterowanie

| Klawisz | Działanie |
|---|---|
| WASD, Shift, Ctrl, spacja | Chód, bieg, kucanie, skok |
| F1 / mysz; strzałki | Przechwycenie myszy; alternatywny obrót widoku |
| E | Podniesienie części, montaż na stojaku albo uzupełnienie płynu |
| Q | Odłożenie trzymanej części na jej półkę |
| LPM / PPM przy stojaku | Dokręcenie / odkręcenie jednego mocowania |
| `[` / `]` | Wybór zamontowanej części do obsługi |
| R przy stojaku | Demontaż wybranej części do ręki |
| I przy stojaku | Próba rozruchu / wyłączenie |
| T | Gaz testowy — wskaźnik obrotów |
| X / Tab | Przekrój silnika / lista części |
| F / F4 | Latarka / synchronizacja pionowa |
| F5 / F9 | Zapis / wczytanie |
| Home | Powrót postaci przed garaż |
| Ctrl+N | Nowy montaż, po potwierdzeniu |
| Esc | Zwolnienie myszy; kolejne naciśnięcie kończy program |

Zacznij od bloku R6 na lewym stole. Podnieś go, podejdź do środkowego stojaka,
wyceluj w stanowisko i naciśnij E. Dokręć mocowania lewym przyciskiem myszy.
Komunikat wskaże brakującą część lub śruby, gdy kolejność montażu jest niepoprawna.

Szczegóły: [instrukcja prototypu](docs/MFC_020_PL.md).

## Układ projektu i weryfikacja

- `gameplay/src/mfc/EngineAssembly.*`: logika montażu, zależności, rozruch i format zapisu.
- `gameplay/src/mfc/GarageScene.*`: wspólne dane geometrii oraz kolizji garażu.
- `src/mfc/MfcApp.cpp`: integracja z rendererem Direct3D 11 i sterowaniem FPP.
- `src/LegacyScene.cpp`: wcześniejsza scena testowa, uruchamiana przez `--scene=test`.
- `horror`: osobna gałąź z projektem Asylum 0.1.9.

Przenośne testy logiki i kolizji:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DEAGE_WITH_BULLET=OFF
cmake --build build --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Workflow sprawdza Linux i Windows oraz uruchamia dwie sceny kontrolne na D3D11
WARP (`--warp --smoke-test` i dodatkowo `--assembled`). Obrazy w artefakcie są
rzeczywistym wynikiem renderowania. WARP sprawdza integrację, nie wydajność GTX 560.

Prototyp ma uproszczone modele części, liczbę mocowań, płyny jako stany logiczne
i testowy obrotomierz. Nie zawiera pełnej symulacji spalania, napędu auta,
narzędzi z momentem dokręcania, audio silnika ani gotowej gry MFC.
