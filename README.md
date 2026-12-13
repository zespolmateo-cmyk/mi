# Mateo Mic Modeler

Wtyczka VST3 (Windows, 64-bit) do modelowania mikrofonów. Nagrywasz jednym mikrofonem, a w miksie brzmisz jak przez wybrany mikrofon ze studyjnej kolekcji. Do toru możesz podłączyć przedwzmacniacz i EQ AIR albo je odłączyć.

Wygląd: logo M, drewniana obudowa, fotorealistyczne mikrofony 3D z okrągłym logo M, scena studyjna z ruchomymi reflektorami, kolorowe skale i animacje.

![Mateo Mic Modeler](docs/screenshot.png)

## Funkcje

| Funkcja | Mateo Mic Modeler |
|---|---|
| Kolekcja mikrofonów | **37 modeli** w 5 grupach: pojemnościowe, dynamiczne, wstęgowe, małomembranowe i perkusyjne. Nazwy zaczynają się od „M-”, a numery modeli są zachowane |
| Wygląd mikrofonów | Każdy mikrofon jest narysowany w 3D (metal, siatka, szczeliny, pianka, gałka obrotowa), ma okrągłe logo M i jest widoczny na scenie oraz w przeglądarce. Od razu widać, jaki to mikrofon |
| Kilka mikrofonów naraz | **1–4 mikrofony jednocześnie**, każdy z kolorem, poziomem, panoramą, fazą Ø, ON/SOLO i **odległością** (opóźnienie 0–100 cm do efektów fazowych). Można mieszać charakterystyki |
| Parametry mikrofonu | **FILTR** (filtry i przełączniki danego modelu), **BLISKOŚĆ** (efekt zbliżeniowy), **OŚ** (0–180°, zmiana barwy poza osią i tylny listek) |
| Twój mikrofon (źródło) | 10 profili korekcji mikrofonu, którym nagrywasz: neutralny, pojemnościowy, dynamiczny typu 58 / 57, lektorski, małomembranowy, wstęgowy, USB/podcast, smartfon/laptop, krawatowy. KOREKTA 0–100%, WEJŚCIE, filtr dudnienia |
| Preamp | **13 przedwzmacniaczy** w module 500, **PODŁĄCZ/ODŁĄCZ** jednym przyciskiem: GAIN 20–70 dB, TRIM, CHARAKTER, kompresor jednym pokrętłem, HPF, Ø, PAD, Hi-Z/Lo-Z, AIR. Ma wskaźnik VU i GR |
| EQ AIR | Niebieski moduł **M-AIR EQ**, który można podłączać i odłączać. Pasma: SUB 10 Hz, 40, 160, 650 Hz, 2,5 kHz oraz półka **AIR** (2,5k / 5k / 10k / 20k / 40k, do +15 dB) |
| Wyświetlacze | charakterystyka kierunkowa (biegunowa) z osią każdego mikrofonu, krzywe pasma każdego mikrofonu oraz krzywa całego toru, wskaźniki IN/OUT |
| AI | **AI DOBÓR MIKROFONU** słucha nagrania (ok. 6 s) i dobiera mikrofon lub parę mikrofonów, filtr, bliskość, oś, preamp, kompresję i EQ AIR. Jest 12 źródeł (wokal, rap, lektor, gitary, bas, stopa, werbel, tomy, overheady, fortepian, smyczki) i 6 charakterów (naturalny, ciepły, jasny, vintage, mocny, agresywny). Wynik ma opis po polsku i jest przycisk COFNIJ AI |
| Presety | **64 presety fabryczne** w 11 kategoriach oraz własne presety (ZAPISZ) |
| Wyjście | SZEROKOŚĆ (M/S), MIX (równolegle z sygnałem bez modelowania), WYJŚCIE, **AUTO** (automatyczne wyrównanie głośności), **HQ 4x** (nadpróbkowanie preampu), BYPASS bez trzasków |
| Interfejs | Skala 80–200% i pełny ekran, GPU, A/B/COPY, UNDO/REDO, MIDI Learn dla każdego pokrętła, przycisk **i** (opisy mikrofonów na scenie), podpowiedzi po polsku |

## Mikrofony

| Mikrofon | Typ | Charakterystyka | Do czego |
|---|---|---|---|
| **M-47K** | lampowy pojemnościowy, lata 50. | kardioida | wokal, gitara akustyczna, wzmacniacz basowy |
| **M-47 FET** | tranzystorowy pojemnościowy, lata 70. | kardioida | stopa, bas, wokal rockowy |
| **M-67 NOS** | lampowy pojemnościowy, lata 60. | kardioida | wokal, gitara akustyczna, fortepian |
| **M-87 Vintage** | tranzystorowy pojemnościowy, lata 70. | kardioida | wokal, gitara akustyczna, wzmacniacz |
| **M-103** | beztransformatorowy pojemnościowy, lata 90. | kardioida | wokal, lektor, gitara akustyczna |
| **M-12** | lampowy pojemnościowy, lata 50. | kardioida | wokal, fortepian, overheady |
| **M-251** | lampowy pojemnościowy, lata 50. | kardioida | wokal, fortepian, overheady |
| **M-414 US** | tranzystorowy pojemnościowy, lata 70. | kardioida | fortepian, overheady, smyczki |
| **M-800** | lampowy pojemnościowy, nowoczesny | kardioida | wokal pop / hip-hop / R&B |
| **M-4050** | tranzystorowy, wielowzorowy | kardioida | wokal, wzmacniacze, chór |
| **M-7** | dynamiczny studyjny / lektorski | kardioida | lektor, wokal, wzmacniacz |
| **M-20** | dynamiczny wielkomembranowy, broadcast | kardioida | lektor, wokal, stopa |
| **M-88** | dynamiczny | hiperkardioida | wokal, wzmacniacz basowy, tomy |
| **M-441** | dynamiczny | superkardioida | wokal, werbel, wzmacniacz |
| **M-58** | dynamiczny wokalowy | kardioida | wokal na żywo, rap, chórki |
| **M-57** | dynamiczny instrumentalny | kardioida | werbel, wzmacniacz gitarowy |
| **M-545** | dynamiczny, lata 60. | kardioida | werbel, wzmacniacz, wokal vintage |
| **M-409U** / **M-409N** | dynamiczny (nowszy / najwcześniejszy) | superkardioida | gitara elektryczna, tomy, wokal |
| **M-421B** / **M-421S** | dynamiczny wielkomembranowy | kardioida | tomy, wzmacniacz gitarowy i basowy |
| **M-77DX** | wstęgowy wielokierunkowy, lata 50. | ósemka | lektor, wokal crooner, dęte |
| **M-160** | wstęgowy, lata 60. | hiperkardioida | wzmacniacz gitarowy, overheady |
| **M-121** | wstęgowy, nowoczesny | ósemka | wzmacniacz gitarowy, dęte |
| **M-4038** | wstęgowy, brytyjski klasyk | ósemka | overheady, dęte, wokal vintage |
| **M-K54** | lampowy małomembranowy | kardioida | gitara akustyczna, smyczki |
| **M-56** | lampowy małomembranowy | kardioida | gitara akustyczna, werbel od spodu |
| **M-84** | tranzystorowy małomembranowy | kardioida | fortepian, overheady, werbel |
| **M-86** | małomembranowy, kapsuły plecami do siebie | kardioida | werbel, gitara akustyczna |
| **M-451** | tranzystorowy małomembranowy | kardioida | overheady, hi-hat, fortepian |
| **M-604** | dynamiczny perkusyjny, kompaktowy | kardioida | werbel, tomy |
| **M-4** | dynamiczny kompaktowy | hiperkardioida | werbel, tomy |
| **M-12A** | dynamiczny, lata 50. | kardioida | stopa, bas, wokal vintage |
| **M-112** / **M-6** / **M-52** | dynamiczne do stopy | kardioida / superkardioida | stopa, floor tom, bas |
| **M-SUB** | głośnik jako mikrofon | szeroka | stopa (sub) |

Krzywe są zbudowane z charakterystyk producentów i opisów z kolekcji. Przy filtrach i przełącznikach użyto podanych tam wartości, np. HPF i PAD w M-67 / M-87, pozycje S1–S3 w M-421, 100/V1/V2 w M-77DX.

## Preampy (moduły 500)

| Preamp | Charakter |
|---|---|
| **M-73 Brit** | brytyjska klasa A z transformatorami: gęsty, ciepły dolny środek |
| **M-73 Red** | zadziorniejszy brat M-73, z przełącznikiem AIR |
| **M-312 US** | amerykański dyskretny op-amp: punch, transjenty do przodu |
| **M-28 Blue** | dyskretny op-amp z mocniejszym transformatorem: gruby i punchowy |
| **M-737 Tube** | czysta lampa: powietrzna góra, gładki |
| **M-Power Tube** | lampa 12AX7: ciepła, dużo 2. harmonicznej |
| **M-GE Germanium** | germanowe tranzystory: miękki, ziarnisty przester |
| **M-69 Desk** | brytyjski stół z lat 60.: zadziorny środek |
| **M-60 Valve** | lampowy stół z lat 60.: ciemniejsza góra, gęstość |
| **M-HV Clean** | ultra-przezroczysty, do nagrań klasycznych |
| **M-Sculpt** | nowoczesna klasa A z kształtowaniem (Shape 1 / Shape 2 na pokrętle CHARAKTER) |
| **M-B1 Green** | dyskretna klasa A z dużymi transformatorami: tłusty dół |
| **M-88 Modern** | współczesna brytyjska klasa A: czystsza, rozciągnięta |

## Kompilacja przez GitHub (jak poprzednie wtyczki Mateo)

1. Utwórz repozytorium na GitHubie i wgraj **całą zawartość** tego folderu, razem z ukrytym folderem `.github`.
2. Workflow *Build Mateo Mic Modeler (Windows VST3)* uruchomi się automatycznie w zakładce **Actions**.
3. Pobierz artefakt **Mateo-Mic-Modeler-Windows-VST3**. W środku są:
   - `Mateo Mic Modeler.vst3`: skopiuj do `C:\Program Files\Common Files\VST3\`,
   - wersja Standalone `Mateo Mic Modeler.exe`,
   - instalator `Mateo-Mic-Modeler-Setup.exe`.

## Szybki start
1. Wstaw wtyczkę na ślad z nagraniem (mono lub stereo) jako **pierwszy** efekt.
2. W sekcji **TWÓJ MIKROFON** wybierz mikrofon, którym nagrywałeś. Na przykład dla nagrania przez typowy dynamiczny wokalowy wybierz „Dynamiczny wokalowy (typ 58)”.
3. **Kliknij mikrofon na scenie**: otworzy się przeglądarka z dużym podglądem i opisem.
   - Klik wybiera i pozwala od razu słuchać.
   - Dwuklik wybiera i zamyka.
   - Kółko myszy na mikrofonie przełącza kolejne modele.
4. **LICZBA MIKROFONÓW 1–4**: dodaj drugi mikrofon i ustaw jego POZIOM, by mieszać charakterystyki.
   - ODLEGŁOŚĆ przesuwa mikrofon w czasie.
   - Ø 180° odwraca fazę.
5. W **MATEO 500 RACK** wybierz preamp strzałkami lub z menu na wyświetlaczu.
   - **PODŁĄCZ** włącza i wyłącza moduł. Odłączony moduł zsuwa się z szyny i dostaje czerwony napis ODŁĄCZONY.
   - To samo działa w module **M-AIR EQ**.
6. Albo kliknij **AI**, wybierz, co nagrywasz, i charakter, kliknij **SŁUCHAJ I DOBIERZ**, a potem odtwarzaj nagranie.

### Skróty
- Ctrl+Z: cofnij. Ctrl+Shift+Z: ponów.
- Shift + przeciąganie: precyzyjna regulacja. Dwuklik: wartość domyślna.
- Prawy klik na pokrętle: MIDI Learn / usunięcie przypisania.

## Uwagi
- **Zdjęcia mikrofonów:** we wtyczce są **własne, rysowane w 3D obrazy mikrofonów** z okrągłym logo M. Zdjęć z kolekcji UA nie użyto, bo to grafiki UA z logotypami producentów. Kształty mikrofonów wzorowane są na zdjęciach poglądowych.
- Nazwy mikrofonów i preampów są własne (prefiks M-). Krzywe i barwy to modele Mateo, a nie kopie cudzego kodu.
- **Pro Tools / AAX:** wtyczka jest w formacie VST3, a Pro Tools wymaga formatu AAX, którego tu nie ma.
- **Latencja:** 4 próbki (HQ 4x: 6 próbek). Wtyczka zgłasza ją do DAW automatycznie.
- **CPU:** 3 mikrofony + preamp + EQ to ok. 3,5% rdzenia w mono i 5,6% w stereo. W trybie HQ 4x: 5,9% / 7,3% (pomiar na maszynie testowej).
- **GPU:** OpenGL jest domyślnie włączony na Windows. Można go wyłączyć w menu SIZE.
- Presety użytkownika: `Dokumenty\Mateo\Mateo Mic Modeler\Presets` (`.mmpreset`).

## Testy (wykonane przy budowie)
- Zmierzona odpowiedź mikrofonów różni się od zaprojektowanej maksymalnie o 0,37 dB.
- Bliskość +100: +7,5 dB przy 100 Hz. Bliskość −100: −5,2 dB.
- Oś (kardioida M-47K):
  - 90°: −3,2 dB przy 1 kHz i −7,9 dB przy 10 kHz,
  - 180°: −15,6 dB przy 1 kHz.
- Zmiana modelu w trakcie odtwarzania odbywa się bez trzasków (przejście 40 ms).
- 64 presety przetworzone bez NaN, z poziomem wyjścia w rozsądnym zakresie. Nazwy są unikalne.
- Układy wejść/wyjść mono→mono, mono→stereo i stereo→stereo działają. Zapis i odczyt stanu są zgodne.
- AI daje różne wyniki dla różnych charakterów, a jedna analiza trwa ok. 5–20 ms.
- Plik VST3 ładuje się w testowym hoście: dźwięk, stan i edytor (1400×880) działają.
