EAGE 0.1.1 – Materials & Lighting Update / Asylum V0.5
Rozpakuj do nowego folderu, uruchom build.bat i build\Release\EAGE.exe.
Nie usuwaj działającej wersji 0.1.0. Nie trzeba instalować Pythona.

11 nowych autorskich proceduralnych tekstur albedo i 11 odpowiadających im map normalnych (512/1024 px). Wszystkie PNG sprawdzone.
Mapy normalne w liniowej przestrzeni barw; albedo sRGB; filtrowanie anizotropowe 4x.
Normal mapping aktywny na F8/F9; na niższych profilach pozostają nowe kolory, faktury i oświetlenie. Materiały metalu, drewna, kafelków i tynku mają różne parametry odbić.
Lamperia, listwy i pasy dekoracyjne tynku są generowane w shaderze na podstawie wysokości. Ograniczono światło kierunkowe i mgłę wewnątrz budynku; wzmocniono lampy. Ograniczenie światła do kondygnacji jest przybliżone, nie zastępuje cieni pomieszczeń.
Sterowanie jak w 0.1.0: F latarka; F3 mgła; F4 VSync; F5 HUD; F6-F9 jakość; F10 culling; F11 cienie latarki (F8/F9 + F).
Geometria, kolizje, rozkład 120 pomieszczeń i system rozgrywki bez zmian.
Nie pobrano fotogrametrycznych tekstur z sieci (brak dostępu do plików). Materiały są proceduralne; nie obiecujemy fotorealizmu. Nie dodano nowych modeli mebli, NPC, muzyki ani misji.
Testy Linux Release: 6/6 CTest, w tym 41/41 przypadków gameplay, import 60304 trójkątów. Kompilacja D3D11/HLSL na Windowsie i wygląd/wykonanie na GTX 560 niezweryfikowane.
Regeneracja materiałów: python blender_scripts/upgrade_materials_v011.py (Pillow + numpy). Wykonać po ewentualnej regeneracji mapy V0.5.
