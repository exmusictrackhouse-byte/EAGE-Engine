# MFC — garaż, montaż R6 i podstawa EAGE 0.2.0

## Cel tej wersji

Ta wersja realizuje uzgodniony pierwszy krok po EAGE 0.1.9: wejście do garażu,
poruszanie się FPP, kolizje, interakcje oraz składanie silnika. Gałąź rozwojowa
to `feature/mfc-garage-0.2.0`. Projekt horroru Asylum zachowano osobno na `horror`.

## Pierwsze uruchomienie

1. Rozpakuj kompletny pakiet Windows. Nie przenoś samego EXE bez `shaders`.
2. Uruchom `EAGE.exe`. Pojawisz się przed otwartym garażem.
3. Naciśnij F1, aby obracać widok myszą, albo używaj strzałek. WASD porusza postacią.
4. Podejdź do pierwszej części na lewym stole — bloku R6. Celownik i opis na dole
   wskazują obiekt w zasięgu 2,8 m. E podnosi część.
5. Przenieś ją do centralnego stojaka i skieruj na niego celownik. E montuje część.
6. Klikaj LPM przy stojaku, aby dokręcać mocowania. Po montażu nowej części
   zostaje ona automatycznie wybrana. Nawiasy `[` i `]` wybierają inne zamontowane części.
7. Dalej zamontuj wał, sześć tłoków i kolejne elementy. Komunikaty wskazują
   brakujące, niedokręcone lub zależne części. Tab pokazuje pełną listę.
8. Podejdź do trzech pojemników przy prawym wejściu. E ustawia kolejno obecność
   oleju, diesla i chłodziwa na stanowisku testowym.
9. Po złożeniu i dokręceniu wszystkich 24 części wyceluj w stojak i naciśnij I.
   Rozruch jest możliwy dopiero po spełnieniu warunków diagnostycznych. T zmienia
   obroty testowe. I wyłącza silnik.

## Montaż i demontaż

Jednocześnie można trzymać jedną część. Q odsyła ją na przypisane miejsce na stole.
Podzespoły można montować dopiero po dokręceniu ich wymaganych poprzedników.
Przykładowo głowica wymaga uszczelki, a akumulator — gotowej wiązki. Zamknięcie
miski i uszczelka głowicy wymagają wszystkich sześciu tłoków.

Demontaż działa w odwrotnej kolejności: zdejmij elementy zależne, odkręć wszystkie
mocowania PPM, a następnie naciśnij R. Podczas pracy silnika montaż i uzupełnianie
płynów są blokowane. X ukrywa obudowy bloku, miski, głowicy i pokrywy, aby pokazać
wewnętrzne części; nie zmienia stanu montażu.

Lista zawiera: blok, wał korbowy, sześć tłoków z korbowodami, pompę oleju, miskę,
uszczelkę głowicy, głowicę, wałek rozrządu, napęd rozrządu, pokrywę zaworów,
mechaniczną pompę wtryskową, kolektory dolotowy i wydechowy, rozrusznik,
alternator, pasek osprzętu, filtr oleju, wiązkę oraz akumulator.

## Zapis postępu

F5 zapisuje, F9 wczytuje. Przy poprawnym stanie wejściowym program zapisuje też
przy zwykłym zamknięciu. Plik znajduje się tutaj:

```text
%LOCALAPPDATA%\ExmusicGames\MFC\garage_v1.save
```

Zapis przechowuje stan części, śrub, trzymanego elementu, płynów i testowego
rozruchu. Pozycja postaci nie jest zapisywana — start odbywa się przed garażem.
Wersja formatu oraz zależności są sprawdzane przed przyjęciem pliku. Błędne lub
niepełne dane nie zastępują bieżącego montażu. Po wykryciu błędu podczas
automatycznego wczytania wyłączony jest automatyczny zapis, żeby zachować plik
do diagnozy; ręczne F5 może świadomie zapisać aktualny stan.

Ctrl+N rozpoczyna nowy montaż po potwierdzeniu. Home przywraca tylko postać przed
garaż i nie kasuje montażu.

## Co jest uproszczone

To szkielet mechanik, z bryłami zastępczymi i uproszczonymi mocowaniami. Ich liczba
i zależności służą grze; nie są instrukcją serwisową konkretnego silnika.
Uzupełnianie płynów ustawia flagi, bez obliczania litrów, przecieków, temperatury
czy zużycia paliwa. Wiązka jest pojedynczym elementem, nie osobnym systemem
podłączania każdego przewodu. Silnik nie generuje momentu napędowego,
a obroty są wskaźnikiem testowym. Brakuje jazdy samochodem oraz audio.

Przedmioty wracają na półkę, nie są swobodnie rzucanymi bryłami. Obiekty garażu
używają jednej wspólnej listy wymiarów do renderowania i kolizji. Kolizje postaci
obsługuje istniejący `SimpleWorld`; nie jest włączony opcjonalny Bullet.

## Sprawdzanie kodu

Testy montażu obejmują kolejność i mocowania, wszystkie sześć tłoków, brak
wiązki i płynów, blokady podczas pracy, pełny demontaż oraz uszkodzone zapisy.
Testy garażu sprawdzają podłoże, przejście frontem, ściany, obejście stojaka,
dojście do wszystkich 24 części i zgodność raycastów ze stołami.

Windows CI dodatkowo kompiluje renderer i HLSL, uruchamia garaż i złożony silnik
na programowym D3D11 WARP oraz zapisuje PNG. Nie mierzy FPS na sprzęcie gracza.
Przełącznik `--scene=test` zachowuje dostęp do sceny EAGE 0.1.9.
