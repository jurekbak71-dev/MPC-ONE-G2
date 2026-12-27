JERZY MPC INSTALLER 0.4.1 — Windows 10/11, MPC One G2 / OS 3.11

Domyślnie: SSH, tak jak w oryginalnym instalatorze 0.1. Bez haseł w GUI.
1. Rozpakuj cały ZIP. Uruchom Jerzy-MPC-Installer.exe.
2. Na MPC: Preferences > Enhancements > Enable Enhancements i External
   Plugin Support. Włącz Developer Mode (tak jak przy wcześniejszym SSH).
   MPC i komputer w tej samej zaufanej sieci. SSH wymaga systemowego
   Windows OpenSSH Client i już działającego dostępu root (bez hasła lub
   dotychczasowy klucz). Nie konfigurujemy ani nie obchodzimy logowania.
3. Kliknij Szukaj SSH. Program sprawdza wyłącznie TCP 22 w aktywnych,
   prywatnych podsieciach IPv4 (do 1024 adresów, na każdej najwyżej /24).
   Wyniki to kandydaci SSH, nie wszystkie muszą być MPC. Wybierz IP
   lub wpisz ręcznie, kliknij Połącz SSH. Weryfikujemy model i ARM64 za pomocą skryptu przesłanego standardowym
   wejściem SSH. W razie błędu pokazujemy odpowiedź model/arch i stderr.
   Zachowujemy weryfikację klucza hosta; używamy dotychczasowej bazy
   znanych hostów wersji 0.1, jeśli istnieje, albo standardowej Windows.
4. Wybierz dysk, preferowana pamięć /storage (jeśli wykryta i zapisywalna,
   nie noexec). Karty oznaczone noexec blokują instalację przez SSH.
5. Domyślna paczka FLstoodio 0.14.0 jest dołączona. Wybierz ZIP pozwala
   wybrać inny pakiet zawierający dokładnie jeden plugin.json i ELF64 AArch64.
6. Zapisz projekt i zamknij wtyczkę na MPC. Kliknij Zainstaluj.
   Program przesyła TAR przez SSH, rozpakowuje do unikalnego katalogu,
   porównuje SHA-256 każdego pliku przed przeniesieniem do VST2 Plugins.
   Aktualizuj zastępuje wyłącznie folder o identycznej nazwie i zachowuje
   poprzednią wersję w Jerzy Backups. Bez automatycznego restartu.
7. Po sukcesie uruchom MPC ponownie. Nie uruchamiaj dwóch wersji FLstoodio
   jednocześnie (te same nazwy portów MIDI).

Wtyczki i dysk: dostępne również w SSH. Lista, nazwy, wersje, rozmiary,
pojemność (jeśli df dostępne), filtr, sortowanie, kosz, przywracanie i
trwałe usuwanie tylko rozpoznanych kopii/kosza lub etapów starszych niż
24 godziny. Kosz nie zwalnia miejsca. Nie usuwa sampli/projektów.
Operacje zdalne wymagają dostępnych na MPC narzędzi POSIX/BusyBox:
sha256sum, stat, find, tar, wc, awk, sort, cut, df i date; do
metadanych base64 lub od. Identyfikacja modelu nie wymaga base64.
Przerwana operacja może pozostawić .jerzy-installer-lock lub etap;
nie usuwaj blokady, dopóki nie zweryfikujesz, że nie trwa inna operacja.
Niepotwierdzone lub niedostępne urządzenie nie jest modyfikowane.

SMB nadal dostępne jako opcja w polu Połączenie. Włącz Network SMB File
Share na MPC, wpisz IP, Otwórz MPC, Znajdź udziały, wybierz nośnik.
Jeśli Windows wymaga poświadczeń, podaj dane SMB. Nie dotyczy SSH.
Możesz również wybrać Kartę SD / USB i Wybierz folder.
W folderze Legacy-SSH pozostawiono stary instalator 0.1.

Instalator nie jest podpisany. Testy na Windows i lokalne testy poleceń
powłoki nie zastępują próby z fizycznym Akai MPC. Po zakończeniu wyłącz
Developer Mode, jeśli nie potrzebujesz SSH.
