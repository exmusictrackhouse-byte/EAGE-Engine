# Weryfikacja gałęzi horror — EAGE 0.1.9

Data: 27 grudnia 2026.

Gałąź odtworzono z kompletnego pakietu Asylum 0.1.9 na bazie commitu
`b66160559a03b1abda6824e85388aea4a7d9bfd6`. Model pozostaje w `world.zip`;
CMake rozpakowuje go do katalogu kompilacji. Źródła i tekstury są w repozytorium.

## Zweryfikowane

- CRC archiwum `world.zip`: poprawne.
- SHA-256 rozpakowanego modelu: `b7e80e9926a7201421e3ab95dd391cb75aff7744d66f2f1bae0838545a2f4d48`.
- Wszystkie 43 referencje tekstur w materiale modelu wskazują istniejące pliki.
- 41 testów bazowego gameplay zakończonych powodzeniem, bez Bullet.
- Test wejścia do szpitala: poprawny ruch i kontakt z podłożem, 1934 bryły kolizji.
- Test schodów: przejście od piwnicy do najwyższej kondygnacji i powrót.
- 120 wejść do pomieszczeń: dostępne i zgodne z wysokością podłogi.
- 65 odcinków korytarzy na pięciu poziomach: przejezdne dla kontrolera postaci.
- Import OBJ: 533900 wierzchołków, 241700 trójkątów, 43 partie materiałów.
- Sektory: 1373 grupy; test zachowania trójkątów, granic i odrzucania poza widokiem zaliczony.

Testy CPU skompilowano i uruchomiono bezpośrednio przez `g++ -std=c++20 -O2`
na Linux. Działa również demo konsolowe gameplay. Rejestracja testu importera
w CTest została uzupełniona przy odtwarzaniu gałęzi.

## Granice weryfikacji

W tym środowisku nie uruchomiono konfiguracji CMake, kompilacji Windows,
renderera Direct3D 11 ani backendu Bullet. Powyższe wyniki dotyczą logiki CPU
i kompletności pakietu zasobów; nie są pomiarem wydajności GPU.
