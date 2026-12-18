# Magnetic Tape Machine — specyfikacja robocza GUI i DSP

**Cel:** jeden efekt stereo insert dla Akai MPC One Gen 2. Cztery niezależne moduły DSP (TAPE, ECHO, DECO/Doubletracker, LO-FI) i jeden ekran sterowania PERFORMANCE. Nazwa robocza; termin DECO oznacza funkcję podwajania taśmowego, nie firmowy produkt ani identyczny algorytm Strymon.

## Wymagania wynikające z rozmowy
Każdy moduł niezależnie włączany, Mix, precyzyjne parametry, łańcuch o zmiennej kolejności, preset całego urządzenia i sceny, Q-Link, dotyk, XY każdego modułu, globalny XY, możliwość wykorzystania padów. Zakładki pozostają wspólne na wszystkich ekranach. Rozdzielić warstwę DSP od GUI oraz sterowania sprzętowego. Żaden zaakceptowany efekt nie może zniknąć w celu uproszczenia implementacji. Dodatkowe funkcje wymienione poniżej są projektem, wymagają realizacji i testów.

## TAPE: magnetofony + rodzaje taśmy
Proponowane charakterystyki: 24-śladowy magnetofon studyjny (inspiracja Studer A800), dwuścieżkowy mastering (ATR-102), domowy szpulowy (B77), europejski studyjny (M15), Portastudio 4-track, kasetowy, lampowy, Custom. Rozłączne rodzaje taśm ferric, niskoszumowa, wysokopoziomowa, chromowa, metalowa, zużyta; kompatybilność typów z maszyną wymaga wdrożenia (GUI na razie pozwala wybrać wszystkie). Prędkości 3.75, 7.5, 15, 30 ips — dostępność docelowo filtrowana według modelu, np. kaseta nie używa 30 ips.

Drive, Bias, Speed i Mix; Hysteresis, dynamiczna kompresja taśmowa, Head Bump, HF Loss; Wow, Flutter, Age, Dropout; Input, Output, Hiss, Crosstalk. Integracja rzeczywistej saturacji magnetycznej i dynamiki; nie zastępować ich wyłącznie statycznym waveshaperem lub EQ. Punkty referencyjne w Notion: JerzyTapeDriveVST3 (branch mpc-gen2) oraz istniejące testy regresji, mierniki i modelowanie. Oryginalne źródła należy zbadać przed importem; nie odczytano kodu tego repozytorium w niniejszym kroku.

## ECHO: czterogłowicowa pętla
Cztery odrębne głowice odczytu z ON/OFF, poziomem, panoramą, względnym położeniem, polaryzacją i indywidualnym send do feedback. Głowica zapisująca i kasująca to elementy modelu pętli. Globalne Time, Feedback, Mechanics, Mix. Płynny motor z bezwładnością, Wow/Flutter, Tape Age, Splice, Slip, stopniowa utrata pasma i szum przy kolejnych obrotach. Free/BPM, podział tempa, Tape Stop/rozruch, Freeze, Oscillate. Ochrona wyjścia, DC blocking oraz kontrolowany feedback z nasyceniem; oscylacja nie oznacza dopuszczenia nieograniczonej amplitudy. Cztery pełne banki głowic (poziom, pan, położenie, send), przełączniki i polaryzacja oddzielne.

Algorytm: jedna prealokowana pętla zapisu, interpolowane odczyty czterech zmiennych punktów, wygładzanie warunków, filtracja i nasycenie w pętli, sprzężenie determinowane przez sumę sendów. Unikać skoków głowic i click/pop. Rozdzielić sterowanie mechaniką drivera GUI od rzeczywiście używanej fazy modelu.

## DECO: stereofoniczny doubletracker
Dwa niezależne wirtualne tory A i B, względne opóźnienie (Lag), Wobble, Drift, Stereo Width, Blend. Tryby Double Tracking, Through-Zero Flanger, Tape Chorus, Stereo Spread, Slapback, Bounce, ADT. Mix Mode Sum / Invert / Bounce; poziomy decków, Rate, Depth, Feedback, Output; Sweep, Sweep Time, Through Zero, Crossfeed; Auto Flange jako momentary. Niezależne modulacje, interpolowane odczyty; ujemny Lag to relatywne wyprzedzenie A/B wymagające fizycznie nieujemnej wspólnej latencji i jej kompensacji. Wykonać pomiary mono, korelacji i opóźnienia; nie traktować dekoracyjnej wartości w GUI jako pomiaru.

## LO-FI: pełne urządzenia odtwarzające
1. Patefon (tuba, ograniczone pasmo, rezonans, mechaniczny szum, płyta szelakowa).
2. Radio lampowe lat 40. (preamp lampowy, AM, monofoniczny głośnik).
3. Gramofon winylowy (wkładka, rumble, igła, trzaski).
4. Radio tranzystorowe (mały głośnik, obudowa, wąskie pasmo).
5. Boom Box (stereo, dynamika, podbicie pasma).
6. Wzmacniacz gitarowy (lampowy/tranzystorowy, kolumny 1×8, 1×12, 2×12, 4×12).
7. Hi-Fi (domowy stereofoniczny tor).
8. Studio Quality (monitory studyjne, możliwy wybór near/far w kolejnej iteracji).
9. Neutral (koloracja wyłączona, punkt porównania).

Age, Distortion, Bandwidth, Mix, Speaker Size, Cab Resonance, Amp Drive, Width, Noise, Crackle, Hum, Rumble, Low/High Cut, Speed Drift, Output. Przełącznik mono/stereo, wybór wzmacniacza i kolumny, IR model/user. Import IR to wymaganie docelowe, nie zaimplementowany importer. Stereo/mono, model głośnika, obudowa, dynamika i nieliniowość oddzielne, a nie zestaw presetów EQ. Dla realistycznych nazw konieczne pomiary lub odpowiedzi impulsowe z legalnego źródła; bez nich charakterystyki inspirowane. Rozważyć import własnych IR i przygotowanie cache offline; bez alokacji podczas audio. Grafiki każdego urządzenia są samodzielnymi stylizowanymi ilustracjami.

## PERFORMANCE i Q-Link
Ekrany mają cztery widoczne potencjometry na bank, wybór banku, deklarowane Q1–Q4. 23 banki łącznie: TAPE 4, ECHO 8, DECO 4, LO-FI 4, PERFORMANCE 3. Mapa `parameter_map.json` zawiera ID i wstępne zakresy, nie zatwierdzoną mapę natywnych indeksów SDK ani ostateczne zakresy akustyczne. Native: cztery Q-Link mogą być grupą z 16 mapowanych parametrów; przełączenie grup i przyporządkowanie sprzętu przetestować na One G2. Nie przypisywać tej samej pozycji do dwóch parametrów przypadkowo.

XY domyślne: Tape Drive/Bias, Echo Time/Feedback, Deco Lag/Wobble, LO-FI Age/Bandwidth, Performance Macro X/Y. Osie można przekierować. Macro X→Tape Drive i Echo Mechanics, Y→Feedback i LO-FI Age (robocza konfiguracja). Latch/Spring, Morph (interpolacja scen), nagrywanie gestów, pętla, synchronizacja do BPM w natywnym DSP, smoothing i Macro Amount. Przypisania i zakresy makr docelowo edytowalne; preview ma mapę osi i demonstracyjne stałe wieloparametrowe makro. Zachować bezpieczeństwo przy zmianach stanu i morfingu; discrete switches nie interpolują się liniowo, czas i częstotliwość interpolować zgodnie ze skalą. Obsługa gestów w HTML działa na czasie przeglądarki, nie synchronizacji z transportem MPC.

Pady 1–4 bypass modułów, 5–8 głowice, 9 Tape Stop (hold), 10 Freeze (toggle), 11 Auto Flange (hold), 12 Oscillate (hold), 13–16 sceny. Fizyczna mapowalność: **NIEZWERYFIKOWANE i ograniczone przez SDK**. Natywny standard efektu nie otrzymuje MIDI od hosta. Dotykowa matryca jest pierwszorzędną funkcją projektową i bezpiecznym fallbackiem. Nie obiecywać dostępu do padów, RGB, velocity/pressure, MIDI Learn dla efektu ani zapisu automatyzacji bez prototypu. Wydzielić integrację sprzętową jako osobny projekt badawczy (host parameter mapping / controller script po potwierdzeniu właściwego API, bez zakładania dostępu do efektowego procesu). Jednoczesność padów i wykonywanie nut, niekradnące nut, zweryfikować osobno.

## Kontrakt animacji
Zasoby są PNG, transparentne tam gdzie ma sens; osobny clean background. Manifest podaje wysokość pojedynczej klatki, układ pionowy i pivot. 128 klatek gałki (od -137° do +137°); 48 klatek szpul i płyty, 32 klatki rolki, 24 klatki przesuwu taśmy, 101 klatek wskazówki VU, 17 klatek wychylenia głośnika; 2–3 stany przycisków, LED i głowic; pusty XY pad i puck. Osobny tonearm oraz wskaźnik strojenia dla radia. Statyczne tablice urządzeń, warianty wyświetlane na podstawie modelu. Specjalne animacje (stop/rozruch, splice, freeze, drift) muszą reagować na stan mechaniki DSP, a nie na sam upływ czasu HUD. Prędkość szpul zależy od prędkości taśmy i promienia nawinięcia, obie niezależne; przy stopie pozycja zatrzymana. Wskazówki VU z filtrowanych peak/RMS lub z poprawnego balistycznego modelu VU, mierniki cyfrowe z prawdziwej telemetrii stereo. W natywnym GUI nie używać nieoznaczonych danych demonstracyjnych. Próbkowanie GUI np. 15–30 Hz do potwierdzenia, zmiana klatki z parametru z kwantyzacją i bez blokującego callbacku audio. Wbudowane animated filmstrip może cyklicznie obracać, ale zależność od realnej prędkości i stopu powinien wyznaczać read-only stan/faza. Puck powiązany z dwoma parametrami. Speaker excursion zależne od niskoczęstotliwościowej składowej DSP, nie przypadkowe pulsowanie. Zależne od modelu warstwy głośnika, igły i tarczy — projekt, wymagają native weryfikacji. Układ `layer_layout.json` jest referencją, nie generatorem obowiązującego formatu.

## Real-time / jakość
Wspólny silnik stereo, separacja od adaptera VST2 i GUI; prealokacja buforów, brak alokacji, blokad, I/O i kosztownej wymiany grafu w audio. Bezpieczna wymiana rankingu modułów poza RT, crossfade przy zmianie grafu i bypass. Kontrola NaN/denormal, limiter ochronny kontrolowany przez projekt. Oversampling 2×/4× tylko nieliniowości z wyrównaniem dry/wet i pomiarem CPU; Eco/Normal/High nie mogą niejawnie zmieniać funkcji bez oznaczenia. Przestrzeń presetów wersjonowana i atomowa, snapshoty, niezależne presety modułów jako wymaganie dalszej implementacji. Mierniki nieautomatyzowalne, poza zapisywanym chunk; weryfikacja thread-safety i host callbacków. Nie wpisywać fikcyjnego CPU i latencji. Browser preview zawiera tylko przykładowe animacje.

## MPC — integracja i testy
Oficjalny SDK: TUI JSON z natywnymi komponentami, PNG, pionowe filmstripy, XYPad (opisane jako mniej przetestowane), mapy Q-Link. Układ 1280×628, ważne elementy poza zasłanianym prawym pasem albo z odpowiednio skonfigurowanym obszarem Q-Link; obecny pasek chain w prawej kolumnie należy w natywnym układzie przenieść lub użyć potwierdzonego qlinkBoundsData. Układ nie jest implementacją TUI. Limit 32 tabów / 8 subtabów na klawisz funkcyjny według dokumentacji. Zachować zamówienia pól JSON i duplikaty kluczy wersji overlay (nie przepuszczać przez zwykły serializer). Etykiety statyczne w PNG tam gdzie host nie pokazuje niepowiązanego labela, zgodnie z wcześniejszym raportem MP Forge/Notion. Sprawdzić renderowanie, nie tylko walidator.

Kolejność wdrożenia:
1. Inspekcja rzeczywistego kodu TapeDrive, ReelEcho, MX Analog Delay, Memory Delay i Stereo Architect. Oryginalna implementacja i licencje, testy regresji przy adaptacji. Nie nadpisywać main ani portów.
2. Nowe niezależne repo / branch dopiero po uzgodnieniu; API DSP + identyfikatory parametrów + konfiguracja presetów. Kompilacja ARM64 dla urządzenia użytkownika i ARM32 dla kompatybilności, walidator SDK.
3. Minimalny dowód GUI na fizycznym Gen 2: PNG, 128 klatek, 4 Q-Linki, XY, 2-stanowy button, zmiana banku, overlay.
4. Odwzorowanie wszystkich kart w TUI/Q-Links, integracja telemetrii, utrzymanie działania przy ukrytym GUI, próba zasobów image filmstrip/współrzędnych.
5. Testy bloków 32/128/512, 44.1/48 kHz, stereo, zmiana parametrów podczas audio, dry/wet, pełny zakres opóźnień i feedback, save/restore, retiming, mono fold-down, długi test stabilności, wiele instancji, p99/max/overruns, porównanie audio z referencjami. Test identyczności po ponownym otwarciu projektu; ARM64 na fizycznym MPC z aktualnym OS. Osobna próba padów/pressure/LED/RGB.
6. Pakiet instalacyjny dopiero po realnym CI i odbiorze. Brak pliku .so i plugin.json w tej paczce jest zamierzony.

## Źródła odczytane w tym kroku
- Notion Przewodnik współpracy (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Notion Jerzy Audio MPC Collection (porty i aktualizacje do 17.12) (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Notion MX Delay, zatwierdzone GUI C Modular Console (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Notion MultiFX Rack Hybrid (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Notion MasterLabX GUI Concept C (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Notion MultiFX RPi DSP/latency (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Notion JERZY MULTIFX instrukcja (prywatny dziennik projektu; adres pominięto w repozytorium publicznym)
- Aktualna dokumentacja inMusic: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/docs/ui-reference.md
- FAQ (MIDI i GUI): https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/docs/faq-and-legal.md
- Supported devices: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/docs/supported-devices.md

Własne wcześniejsze raporty w Notion to kontekst historyczny, nie świeże potwierdzenie CI, kodu ani testów na MPC.
