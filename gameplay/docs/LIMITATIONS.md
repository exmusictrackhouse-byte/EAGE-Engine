# Ograniczenia i ryzyka (stan faktyczny)

1. **Backend Bullet jest niesprawdzony**: nigdy nie był kompilowany z prawdziwymi nagłówkami (kontrola składni tylko na moich atrapach API). Cała walidacja logiki dotyczy `SimpleWorld`. Zachowanie na Bullet (kontakty startowe, normalne zamiatania, penetracja) może się różnić i wymaga strojenia na Windows.
2. **CMake, MSVC, D3D11, HLSL**: niesprawdzone (brak narzędzi). `EngineBridge.h` i `SkinnedVS.hlsl` nie były kompilowane.
3. **Nie widziałem repozytorium** ani `main.cpp`; konwencje osi, układ katalogów i integracja z rendererem to założenia.
4. **Geometria**: tylko pudełka AABB (SimpleWorld) / pudełka w Bullet. Brak siatek trójkątów, ramp jako brył skośnych w SimpleWorld, obróconych pudełek. Kapsuły zawsze pionowe.
5. **Drzwi**: kolizja to dwa stany (zamknięte/otwarte), przełączane w połowie ruchu; w trakcie obrotu przejście bywa chwilowo możliwe/blokowane przybliżeniem. Kąt animacji jest ciągły. Drzwi wymagają osiowo-wyrównanych kierunków (±X/±Z).
6. **Dynamika w SimpleWorld**: tylko spadanie i spoczynek (bez obrotów, tarcia, kolizji dynamiczne–dynamiczne). Pełna dynamika tylko w Bullet.
7. **Postać**: brak ześlizgu ze zbyt stromych zboczy jako osobnego trybu, brak ruchomych platform, brak pchania obiektów dynamicznych, brak interakcji kapsuła–kapsuła (NPC/gracz mogą się przenikać).
8. **Animacje**: brak importera, brak root motion, IK, warstw/masek kości, zdarzeń w klipach, interpolacji sześciennej. Nlerp zamiast slerp. Limit 64 kości.
9. **Nawigacja**: siatka statyczna (pełna przebudowa `RebuildRegion`), NPC sami nie otwierają drzwi (zamknięte drzwi blokują ścieżkę; `edgeMask` bez `LayerDoor` pozwala je ignorować, ale kontroler i tak zatrzyma się na drzwiach). Brak unikania innych NPC, brak percepcji/AI zachowań. `cellSize` < głębokość stopnia.
10. **Wydajność**: pomiary orientacyjne tylko z maszyny testowej (patrz TEST_REPORT), **nie z i7-920/GTX 560**. Bullet jednowątkowo. Nie twierdzę, że cele wydajnościowe są osiągnięte.
11. Niewykonane: profilowanie na docelowym sprzęcie, testy długotrwałe, sterowanie padem, zapis/odczyt stanu.
