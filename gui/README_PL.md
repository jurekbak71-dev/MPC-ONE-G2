# Magnetic Tape Machine — GUI Design Kit 0.1
**18.12.2026 · projekt interfejsu do oceny, bez DSP i bez natywnego pakietu MPC.**

## Jak uruchomić
Rozpakuj ZIP. Otwórz `Magnetic_GUI.html` w zwykłej przeglądarce (plik samowystarczalny, bez serwera i bez sieci). Przełączaj zakładki, obracaj pokrętła przeciągając w pionie, używaj kółka myszy/strzałek, dotykaj XY i padów. Przyciski PAUSE / ANIMATE sterują prezentacją animacji, nie transportem MPC. SAVE zapisuje preset w bieżącej sesji; EXPORT zapisuje JSON, IMPORT odczytuje JSON. Nie jest to format presetu MPC. Nie jest to działający efekt audio.

Interfejs i sygnalizacja mierników są wyraźnie oznaczone GUI DEMO / NO AUDIO. Wartości telemetryczne są demonstracyjne, nie pochodzą z DSP. Plansze `previews/*-board.png` są odrębnymi renderami projektu, nie zrzutami uruchomionego interfejsu.

## Zawartość
- `Magnetic_GUI.html` — samowystarczalna interaktywna makieta.
- `Magnetic_GUI_Boards.png` — plansza pięciu ekranów.
- `previews/` — pięć projektów 1280 × 628 oraz plansza urządzeń LO-FI.
- `assets/` — 50 oryginalnych PNG, osobne warstwy oraz pionowe filmstripy.
- `layers/` — pięć czystych baz ekranów, bez ruchomych obiektów.
- `asset_manifest.json` — wymiary, liczba klatek, pivot, proponowane powiązanie stanu każdego zasobu.
- `layer_layout.json` — referencyjne położenia warstw projektowych. Nie jest to natywne TUI.json, nie jest automatycznie zgodne z SDK.
- `parameter_map.json` — 116 unikalnych roboczych identyfikatorów, definicje zakresów i 23 banki po cztery parametry Q-Link; indeksy są propozycją, nie ABI.
- `source/` — generatory grafik, plansz, HTML, map oraz testy.
- `SPECYFIKACJA_PL.md` — zebrane wymagania, architektura i kontrakt animacji.
- `TEST_RESULTS.txt` — wyniki testów oraz ograniczenia.
- `SHA256SUMS.txt` — kontrola integralności plików paczki (z wyłączeniem samej listy).

## Konwencja grafiki
Oryginalna konsola w kolorze grafitowym, jasny metalowy panel sterowania, akcenty bursztynowy/zielony/błękitny, odrębne renderingowane mechanizmy i czytelna hierarchia. Jest to wybór projektowy do zatwierdzenia, nie kopia sprzętu Strymon ani modeli magnetofonów. Grafika jest stylizowaną ilustracją sprzętu, nie fotografią. Publiczne nazwy urządzeń są inspiracjami, nie zweryfikowanymi emulacjami pomiarowymi.

Nie instaluj plików na MPC jako plugin. Do tego potrzebny jest rzeczywisty adapter DSP, kompilacja, manifest, TUI, mapy Q-Link i odbiór na Twoim urządzeniu.
