JERZY MPC INSTALLER 0.2.0 — Windows 10/11, MPC One G2 / OS 3.11

1. Rozpakuj CAŁY ZIP do zwykłego folderu. Uruchom Jerzy-MPC-Installer.exe.
   To niesygnowany program użytkownika, nie wymaga Pythona ani SSH.
2. MPC: MENU > Preferences > Enhancements > Enable Enhancements;
   włącz External Plugin Support i Network SMB File Share.
   Ustaw hasło. Komputer i MPC muszą być w tej samej zaufanej sieci.
3. Wpisz IP z ekranu MPC. Kliknij Otwórz MPC. Windows może poprosić
   o dane logowania; użyj danych widocznych w ustawieniach MPC.
   Program nie pobiera ani nie zapisuje hasła. Zamknij Eksplorator.
4. Kliknij Znajdź udziały. Wybierz udział odpowiadający karcie SD/USB.
   Jeżeli lista SMB nie działa, skopiuj z Eksploratora właściwą ścieżkę
   udziału lub folderu (np. \\192.168.1.50\SD) do pola Nośnik MPC.
   Nazwa SD jest tylko przykładem. Możesz także wybrać fizyczny nośnik.
5. Domyślna paczka FLstoodio 0.6.0 jest dołączona. Możesz wybrać inny ZIP
   z dokładnie jednym plugin.json i biblioteką ELF64 AArch64.
6. Zapisz projekt i zamknij wtyczkę na MPC. Kliknij Zainstaluj.
   Program sprawdza pakiet, kopiuje do folderu tymczasowego, porównuje
   SHA-256 każdego pliku i dopiero potem przenosi folder do VST2 Plugins.
   Istniejącej paczki nie nadpisuje. Aktualizuj zastępuje wyłącznie folder
   o identycznej nazwie i zachowuje poprzednią wersję w Jerzy Backups.
   Różne wersje/nazwy pozostają obok siebie. Nie uruchamiaj dwóch instancji
   FLstoodio naraz (identyczne porty MIDI).
7. Po sukcesie zapisz projekt i uruchom MPC ponownie. Nie wykonujemy
   automatycznego restartu, nie zmieniamy systemu MPC.

Nie przeszukuje całej sieci. Wyszukuje udziały wskazanego adresu IP.
Jeżeli serwer nie udostępnia właściwego nośnika lub nie ma zapisu,
instalacja nie jest możliwa przez SMB. Użyj karty SD/USB.
W razie utraty połączenia sprawdź komunikaty i folder Jerzy Backups.
Program nie sprawdza, czy dana wtyczka jest zgodna z wersją firmware,
nie potwierdza podpisu producenta; instaluj tylko zaufane paczki.

W folderze Legacy-SSH znajduje się poprzednia wersja 0.1 z własną
instrukcją. To oddzielny program (wymaga Pythona i SSH).
