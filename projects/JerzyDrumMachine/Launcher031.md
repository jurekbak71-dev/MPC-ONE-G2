# Jerzy Drumlog Launcher v0.3.1

Zachowaj własne pliki z Content przed wymianą wersji. Paczka zawiera katalog jerzy-drumlog z launcher.json, start.sh, przyciskiem, programem ARM64 i próbkami. Wymaga SDL2, ALSA i dostępu do ekranu oraz wyjścia audio. Skrypt nie zatrzymuje usług MPC.

## Obsługa

Dotknij jednej z sześciu zakładek. Wybierz partię w rzędzie BD–MULTI, potem kroki na dole. Banki A–D pokazują odpowiednio kroki 1–16, 17–32, 33–48 i 49–64. Włączenie późniejszego kroku wydłuża pętlę danej partii. GRID otwiera dodatkowy widok wszystkich partii, PANEL wraca do instrumentu. PLAY uruchamia sekwencer. Obracaj regulatory pionowym ruchem palca.

- DRUMS — czasy wybrzmiewania, strojenie, charakter, głośność i panorama.
- SAMPLE — niezależne SP1 oraz SP2. Aby wymienić próbki, zamknij aplikację i podmień SP1.wav oraz SP2.wav w Content.
- MULTI — Engine przełącza VPM, NOISE i USER. W USER wybierz WAV albo jeden z dziewięciu wariantów Dual. Fala WAV pochodzi z Content/USER.wav.
- SEQ — wybierz partię i parametr przyciskiem TUNE / DECAY / GAIN / PAN. Włącz PLAY i REC, poruszaj odpowiednim pokrętłem. Wyłącz REC przed kolejnym obiegiem. CLEAR usuwa ruch wybranego parametru. MOTION przełącza odczyt. W trakcie nagrania wybór partii pozostaje zablokowany.
- FX — delay, pogłos i Master Drive na sumie stereo.
- MIX — głośność jedenastu partii i panorama aktualnej partii. MUTE i SOLO są dostępne na wszystkich ekranach.

## MIDI

Aplikacja udostępnia wejście ALSA Sequencer Drumlog In, jeśli system oferuje tę usługę. Można połączyć źródło z tym portem lub przed startem ustawić DRUMLOG_MIDI_SOURCE na adres klient:port. Bez podanego źródła program czeka na połączenie z zewnątrz. Nuty 36–46 wyzwalają kolejne partie, 47–127 sterują wysokością Multi. FOLLOW pozwala wyłączyć zmianę partii podczas gry. Odbiór fizycznych padów MPC zależy od ich udostępnienia i routingu w systemie. Nie potwierdzono go na urządzeniu.

Stan sekwencera i Motion jest przechowywany do zamknięcia programu. Wersja eksperymentalna.
