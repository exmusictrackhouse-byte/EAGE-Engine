EAGE 0.1.0 / ASYLUM V0.5 – World Layout + Graphics Preview
==========================================================
Rozpakuj do NOWEGO katalogu, uruchom build.bat, potem build\Release\EAGE.exe.
Zachowaj działające EAGE 0.0.8. Nie trzeba instalować Pythona ani Blendera:
modele, kolizje i PNG są już wygenerowane. Generator zapasowy wymaga Pillow i numpy.

Sterowanie: WASD, strzałki (kamera), Shift bieg, Ctrl kucanie, Spacja skok.
F latarka; F2 wolna kamera; F3 mgła; F4 VSync; F5 HUD FPS;
F6 niskie (bez lamp punktowych), F7 średnie (domyślne, 3 najbliższe lampy),
F8 wysokie (4 lampy), F9 ultra (6 lamp), F10 culling, F11 cienie latarki.
Cienie latarki działają w założeniu tylko przy włączonej latarce i F8/F9.
Domyślnie wyłączone, żeby nie obciążać GTX 560. Nie są to cienie wszystkich lamp.

Mapa 156 x 76 m, teren 400 x 400 m, 5 kondygnacji, 120 pomieszczeń.
Korytarze główne wzdłuż X przy Z=-20,0,20; poprzeczne łączniki X=-42 i +42.
Centralny hol X=0, klatka schodowa w dotychczasowym miejscu Z=8..17.
Radiowęzeł na 2. piętrze, wejście X=22 Z=-17 Y=8 (od korytarza Z=-20).
Dane pomieszczeń: assets/asylum_v04/layout_v05.json.
Nazwa katalogu assets/asylum_v04 zachowana celowo dla kompatybilności.
Nowe tekstury proceduralne, podłogi, sufity, wyposażenie, drzewa, wózki,
deski, szyldy i dekoracje. Część mebli stanowi statyczne modele zastępcze.
245 pozycji lamp, lokalne światła z migotaniem, mipmapy tekstur.
Eksperymentalna mapa cienia latarki 512x512. Brak cieni lamp punktowych.
60304 trójkąty, 19 partii materiałów, 1584 statyczne bryły kolizyjne.
Brak streamingu z dysku; culling jak w 0.0.8. Nie obiecujemy wzrostu FPS.

Testy Linux Release: 41 testów gameplay + 5 testów integracyjnych;
120 wejść do pokojów, 65 odcinków korytarzy, schody, wejście główne, import.
Wszystkie zaliczone. Windows/D3D11/HLSL i GTX 560 NIE zostały przetestowane.
Radiowęzeł jest miejscem na przyszłą misję: muzyka i interakcje nie działają.
Brak finalnych modeli wysokiej jakości, NPC, Bullet, pełnego systemu drzwi,
kompletnej oprawy dźwiękowej i fabuły. Jest to rozszerzony prototyp, nie finalna gra.
