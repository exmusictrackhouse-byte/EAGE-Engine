EAGE 0.0.8 - Performance Update / Asylum V0.4.2
================================================
Uruchom build.bat, potem build\Release\EAGE.exe. Zachowaj 0.0.7.
Nowe klawisze: F6 niskie (80m, bez specular), F7 srednie (130m, bez specular),
F8 wysokie (200m, domyslne), F9 ultra (250m, spekulary jak w wysokich).
F10 przelacza frustum culling dla porownania; F4 VSync, F5 HUD, F3 mgla, F latarka.
Pasek tytulu: FPS, CPU submit (aktualizacja gry i wysylanie polecen, bez Present), GPU ms (asynchroniczny pomiar, n/a jesli brak probki), Draw i Tri (tylko mapa), Q 1-4, Cull.
Rozdzielczosc jak w 0.0.7: 1280x720. Nie ma zmiany tekstur ani ukladu pokoi.
Sektory generowane przy imporcie, w buforach per material. Sasiednie zakresy indeksow laczone kosztem niewielkiej ilosci dodatkowych trojkatow. Brak streamingu z dysku.
Fizyka: odrzucanie odleglych AABB przed dokladnym sweep i penetration; nadal liniowy przeglad bryl.
Test Linux Release: 41 testow eage_tests + przejscie + schody + sektory; wszystko zaliczone. 31704 trojkaty, 486 sektorow; w testowej pozycji startowej 25078 trojkatow wyslanych w 27 draw callach (liczba wywolan moze wzrosnac wzgledem 0.0.7). Wynik na GTX 560 nieznany. Windows, HLSL i DirectX 11 nie byly uruchomione tutaj. Bullet nadal wylaczony.
Kolejny etap: Asylum V0.5 / 0.0.9 - wiecej korytarzy, poprawa ukladu pomieszczen; 0.1.0 tekstury i detale.
