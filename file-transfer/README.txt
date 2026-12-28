Jerzy MPC Transfer 0.5.0 — Windows 10/11, MPC One G2 3.11

1. Rozpakuj ZIP. Uruchom Jerzy-MPC-Transfer.exe. Na MPC włącz Developer Mode
   i połącz urządzenie oraz komputer z tą samą zaufaną siecią.
2. Wpisz IP MPC (domyślnie ostatnio podany adres 192.168.100.32) i Połącz.
   Korzystamy z systemowego OpenSSH (root, istniejące uwierzytelnianie,
   bez wpisywania hasła). Zachowujemy weryfikację kluczy hosta SSH.
3. Dwuklik otwiera folder. Pamięć MPC = /storage, SD/USB = /media,
   NVMe = /nvme. Możesz wpisać dowolną ścieżkę i wybrać Przejdź.
4. Wybierz na MPC katalog docelowy, a potem Wyślij pliki/folder lub
   przeciągnij je z Eksploratora. Nie nadpisujemy istniejących elementów.
   Plik idzie bezpośrednio przez SSH, folder przez systemowy tar.
5. Pobierz zapisuje zaznaczony plik/folder na PC. Wtyczka ZIP rozpakowuje
   pojedynczą wtyczkę do VST2 Plugins w aktualnym folderze (wybierz główny
   katalog dysku albo sam VST2 Plugins). Zatrzymaj MPC, zapisz projekt
   i uruchom ponownie MPC po skopiowaniu wtyczki.
6. Nowy folder tworzy katalog. Usuń działa po potwierdzeniu i jest trwałe.
   F2 pozwala zmienić nazwę. Zapisy wyłącznie w katalogach danych
   /storage, /nvme, /media/... i /mnt/... (także po rozwiązaniu dowiązań).
   System jest dostępny do odczytu, nie modyfikujemy systemu.

Nie ma skanowania sieci, sondy modelu/architektury, zarządzania kopiami,
instalowania zdalnego pomocnika, haseł, ani automatycznego restartu.
Nie jest wymagany serwer SFTP; używamy standardowego SSH i poleceń powłoki.
Program nie jest podpisany. Przy wykryciu przez Defender nie wyłączaj
ochrony; podaj nazwę wykrycia. Nie potwierdzono pracy na fizycznym MPC.
