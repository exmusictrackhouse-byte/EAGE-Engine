EAGE 0.1.9 - ASYLUM CINEMATIC GRAPHICS
====================================
Pelna paczka zrodlowa, rozbudowana bezposrednio z EAGE 0.1.4.

URUCHOMIENIE (Windows x64, Visual Studio 2026 lub 2022, CMake)
1. Rozpakuj do NOWEGO katalogu. Zachowaj dzialajaca wersje 0.1.4.
2. Uruchom build.bat.
3. Uruchom build\Release\EAGE.exe.
Nie musisz instalowac Pythona ani Blendera, bo modele i tekstury sa juz w paczce.

GRAFIKA
- Scene renderowana do liniowego bufora HDR R16G16B16A16_FLOAT.
- Dwa dodatkowe pelnoekranowe przebiegi: proceduralne niebo i koncowy tonemapping.
- Nocne niebo z ksiezycem i chmurami, chlodne swiatlo, cieple lampy.
- F8/F9: bloom, lekka winieta, mocniejsze mapy normalnych, zacieki w przestrzeni swiata.
- Mokre fragmenty podlog i nawierzchni z przyblizonymi refleksami oraz mgla przy podlozu.
- Mapa cienia latarki 1024x1024, filtrowanie 4 probkami na F9.
- Elewacja 2048x2048, nowe materialy rur, kafli, odlamkow, szyb i tablic.
- Dodatkowe rury, uchwyty, grzejniki, obudowy lamp, glosniki, dekoracyjne
  szczatki szyb, drobny gruz, drzewa oraz detale dachu i zadaszenia.
- 120 pomieszczen, 1934 kolidery, 214 wpisow swiatel: bez zmian wobec 0.1.4.
- 241700 trojkatow, 43 partie materialowe. 77 PNG, w tym 31 map normalnych.

SKROTY
F6 Low, F7 Medium, F8 High (domyslnie), F9 Ultra.
F2 freecam (WASD, Q/E wysokosc, strzalki kierunek), F3 mgla, F4 VSync,
F5 HUD, F10 culling, F11 cienie latarki (F8/F9 + wlaczona latarka), F latarka.

TESTY I OGRANICZENIA
Lokalna kompilacja C++ na Linuxie: 6/6 zestawow CTest, importer OBJ OK.
Identyczne pliki kolizji, pomieszczen, swiatel i layoutu jak w 0.1.4.
Nie kompilowano Windows/D3D11 ani HLSL w tym srodowisku. Nie zmierzono FPS
na GTX 560 i nie potwierdzono wizualnego wyniku renderera. To paczka do testow.
Materialy proceduralne, nie skany fotograficzne. Odbicia sa przyblizonymi
refleksami materialow, nie odbiciem geometrii (SSR/ray tracing).
Mgla przy podlozu jest efektem w shaderze powierzchni, nie prawdziwa objetosciowa.
Cienie dynamiczne dotycza latarki; lampy lokalne nadal bez osobnych shadow map.
Nowe dekoracje nie maja kolizji. Nie dodano fabuly ani misji.
Grafiki koncepcyjne wyznaczaja kierunek; nie sa screenami z tej wersji.

Opcjonalna regeneracja mapy: python blender_scripts/generate_asylum_v019.py
(zainstalowane numpy i Pillow); --keep-textures uzywa gotowych materialow.
