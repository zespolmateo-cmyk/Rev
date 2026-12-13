# Mateo Reverb Pro

Wtyczka VST3 (Windows, 64-bit): pogłos surround i 3D w jednym module. Ma dwa silniki (**PRISM** i **AURA**), dynamiczne odmaskowywanie, ponad 1250 presetów i asystenta AI.
Wygląd: żółty moduł, srebrne pokrętła i przyciski 3D, kolorowe skale, logo M, drewniana obudowa.

![Mateo Reverb Pro](docs/screenshot.png)

## Funkcje

| Funkcja | Mateo Reverb Pro |
|---|---|
| Dwa silniki w jednej wtyczce | **PRISM**: precyzyjny, czytelny, z pełną kontrolą ataku, odbić i ogona. **AURA**: bujny, gęsty, muzyczny, z głęboką modulacją. Oba mają 8 typów przestrzeni: Hall, Chamber, Room, Plate, Church, Ambience, Studio, Arena |
| Formaty kanałów | od **mono do 9.1.6**: stereo, LCR, quad, 5.0, 5.1, 7.0, 7.1, 5.1.2, 5.1.4, 7.0.2, **7.1.2**, 7.0.4, **7.1.4**, 7.1.6, 9.1.4, **9.1.6**. Wejście: mono, stereo lub ten sam format co wyjście |
| Przestrzeń 3D | kierunkowe wczesne odbicia rozkładane na głośniki (z wysokością) i ogon FDN z 16 linii, osobny i zdekorelowany w każdym kanale |
| Odmaskowywanie | dynamiczne i adaptacyjne, w 8 pasmach. Utrzymuje dialog, wokal i instrumenty prowadzące wolne od pogłosu, także w surround (osobne działanie dla przodu/centrum, boków i tyłu/góry). Klucz: wejście, przód/centrum lub sidechain |
| Presety | **1264** z wyszukiwaniem po słowach kluczowych (polskie i angielskie, np. „vocal dark”), wielokrotnym tagowaniem, ulubionymi i własnymi tagami. **Import presetów Stratus / Symphony** (pliki XML) |
| Widok balansu | udział pogłosu w 9 grupach głośników (przód L/R, centrum, LFE, szerokie, surround, tył, góra przód / środek / tył), w pełni automatyzowalny. Widok 3D pozwala kliknąć głośnik i przeciągnąć |
| Barwa | globalny **Tilt EQ** (ciemniej/jaśniej), low cut, high cut, mnożniki czasu dla basu i góry |
| Efekty kreatywne | **Reverb Freeze**, **Chorus**, **Gate** (gated reverb) |
| Tempo | synchronizacja predelay i czasu pogłosu z tempem, **tłumienie ogona** (ducking) |
| Precyzyjna kontrola | atak, wczesne odbicia (poziom, rozstaw, dyfuzja), ogon (poziom, gęstość, zwrotnice), modulacja, szerokość |
| Kolor i dynamika | **przester** i **kompresor** na pogłosie |
| AI | **AI REVERB ASSIST**: słucha materiału i dobiera silnik, przestrzeń, czas (z tempem), barwę, odmaskowanie, balans surround i efekty. Poziom pogłosu wylicza z symulacji na Twoim nagraniu |
| Kontrolery sprzętowe | MIDI Learn dla każdego pokrętła |
| Interfejs | rozmiary S / M / L / XL / **4K (200%)**, płynne skalowanie, pełny ekran, akceleracja GPU, cofnij/ponów, porównanie A/B, podpowiedzi po polsku |

## Kompilacja przez GitHub (jak poprzednie wtyczki Mateo)

1. Utwórz repozytorium na GitHubie i wgraj **całą zawartość** tego folderu, razem z ukrytym folderem `.github`.
2. Workflow *Build Mateo Reverb Pro (Windows VST3)* uruchomi się automatycznie w zakładce **Actions**.
3. Pobierz artefakt **Mateo-Reverb-Pro-Windows-VST3**. W środku są:
   - `Mateo Reverb Pro.vst3`: skopiuj do `C:\Program Files\Common Files\VST3\`,
   - wersja Standalone `.exe`,
   - instalator `Mateo-Reverb-Pro-Setup.exe`.
4. Ustawienia surround w DAW:
   - **Cubase / Nuendo:** wstaw wtyczkę na ścieżkę lub grupę 7.1.4 (lub inną). Wtyczka zgłasza obsługiwane układy.
   - **Reaper:** ustaw liczbę kanałów ścieżki (np. 12 dla 7.1.4) oraz piny wtyczki.

## Szybki start
- **PRESETY:** wpisz np. `wokal plate`, `surround hall`, `perkusja room`, `dialog` lub kliknij tagi (można wybrać kilka naraz).
  - Klik w preset = odsłuch, dwuklik = wczytaj i zamknij.
  - Przyciski `+ Tag` i `Ulubione` dodają własne oznaczenia.
- **Import Stratus / Symphony:** w przeglądarce kliknij *Import* i wybierz pliki XML presetów albo cały folder. Parametry są rozpoznawane po nazwach (czas, predelay, poziomy odbić i ogona, mnożniki basu/góry, filtry, rozmiar, mix) i przeliczane na Mateo Reverb Pro. Zaimportowane presety dostają tag `import`.
- **AI:** kliknij **AI**, wybierz, co przetwarzasz i jaki charakter chcesz, kliknij *SŁUCHAJ I DOPASUJ* i odtwarzaj materiał ok. 6 s.
  - Wynik zostaje zastosowany od razu, z opisem po polsku. *Cofnij zmiany AI* przywraca poprzednie ustawienia.
  - Na szynie efektowej ustaw MIX 100%. AI podaje wtedy sugerowany poziom wysyłki.
- **Balans 3D:**
  - suwaki grup w dolnej sekcji (nieaktywne grupy, których nie ma w bieżącym formacie, są przygaszone),
  - albo kliknij głośnik w widoku 3D i przeciągnij w pionie.
- **Odmaskowywanie:** włączone domyślnie (40%).
  - Dla dialogu w 5.1/7.1 ustaw klucz *Wejście: przód/centrum*.
  - Parametr *SURROUND* decyduje, jak mocno czyszczone są boki, tył i góra.

### Skróty
- Ctrl+Z: cofnij. Ctrl+Shift+Z: ponów.
- Shift + przeciąganie: precyzyjna regulacja. Dwuklik: wartość domyślna.
- Prawy klik na pokrętle: MIDI Learn / usunięcie przypisania.

## Uwagi
- **Silniki PRISM i AURA są własnymi algorytmami Mateo.** Odpowiadają funkcjom Stratus/Symphony (precyzyjny i bujny pogłos), ale nie są kopią kodu Exponential Audio. Nazwy i grafika są własne.
- **Import presetów** jest heurystyczny, bo format plików Exponential Audio nie jest publicznie opisany. Rozpoznawane są typowe nazwy parametrów w XML. Nie miałem prawdziwych plików do testu, więc sprawdzony jest tylko przykładowy XML. Jeśli Twój plik się nie wczyta, przyślij go, a dopasuję mapowanie.
- **Pro Tools / AAX:** wtyczka jest w formacie VST3. Pro Tools wymaga formatu AAX, którego tu nie ma.
- **Latencja:** 0 próbek.
- **CPU:** ok. 5% rdzenia w stereo i ok. 11% w 9.1.6 (testowa maszyna 2,1 GHz). Na typowym komputerze ok. połowy tego.
- **GPU:** OpenGL jest domyślnie włączony na Windows. Można go wyłączyć w menu SIZE.
- Presety użytkownika: `Dokumenty\Mateo\Mateo Reverb Pro\Presets` (`.mrpreset`). Tagi i ulubione: `tags.xml`.

## Testy (wykonane przy budowie)
- RT60 zmierzony względem ustawionego: 0,5 s → 0,53 s; 1 s → 0,97 s; 2,2 s → 2,07 s; 5 s → 4,61 s (oba silniki).
- Wszystkie formaty do 9.1.6: równa energia we wszystkich kanałach i zdekorelowane ogony.
- Freeze: poziom stały po 8 s (−34,4 → −34,6 dB).
- Odmaskowywanie (80%): pogłos −12 dB podczas fraz wokalu, w przerwach rozkwita (−4,7 dB).
- Test obciążeniowy (30 s, maksymalna modulacja, 7.1.4): stabilnie, bez NaN.
- 181 presetów przetworzonych bez NaN. Zapis i odczyt stanu działa.
- AI trafia w docelowy poziom pogłosu z dokładnością ±0,1 dB, w czasie ok. 0,4 s.
- Plik VST3 ładuje się w testowym hoście: dźwięk, stan i edytor działają.
