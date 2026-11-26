# Lagranges_Points

Aplikacja desktopowa (C++ / Qt 6) do wizualizacji punktów Lagrange'a L1–L5 w układach dwóch i więcej ciał niebieskich. Pozycje punktów liczone są numerycznie, a układ pokazany jest w interaktywnym widoku 3D (OpenGL), w którym ciała krążą po orbitach, a punkty Lagrange'a obracają się razem z planetą.

<!-- Dodaj zrzut ekranu: ![Zrzut ekranu](docs/screenshot.png) -->
Najważniejsze funkcje
Widok 3D w czasie rzeczywistym: orbity, ciała, znaczniki L1–L5, trójkąty równoboczne L4/L5 i oś L3–L2, kamera orbitalna sterowana myszą.
Gotowe układy: Słońce–Ziemia, Ziemia–Księżyc, Słońce–Jowisz (trojańczycy), Słońce–Ziemia–Jowisz oraz demo z dużą planetą.
Własny układ: od 2 do 8 ciał, dla każdego nazwa, masa i odległość od środka układu.
Środek układu = najcięższe ciało. Gdy zmienisz masy tak, że środkiem zostaje inne ciało, odległości pozostałych ciał są resetowane.
Kontrola poprawności fizycznej: ciała leżące za blisko środka (poniżej granicy Roche'a) nie są akceptowane, a program prosi o podanie większej odległości.
Stabilność L4/L5: układ oznacza, czy punkty trójkątne są stabilne (m1/m2 > 24,96). Punkty niestabilne dostają czerwoną poświatę.
Trzy języki interfejsu: polski, angielski i niemiecki, przełączane na żywo w Ustawieniach.
Zapis i wczytywanie ustawień do wielu plików .lgp, z automatycznym przywracaniem ostatniego stanu po uruchomieniu.
Sterowanie
Widok 3D (okno Start)
Akcja	Działanie
Lewy przycisk myszy + ruch	obrót kamery wokół środka układu
Kółko myszy	zoom
Spacja	pauza / wznowienie
+ / -	szybszy / wolniejszy upływ czasu
R	czas symulacji od zera
1–9	wybór układu (presety i własny układ)
L	pokaż / ukryj znaczniki L1–L5
O	pokaż / ukryj orbity
T	pokaż / ukryj trójkąty równoboczne i oś L3–L2

Układ można też wybrać z listy w panelu po prawej stronie. Panel pokazuje opis układu (μ, stabilność L4/L5, współrzędne L1–L5 w km), czas symulacji, prędkość i stan pauzy.

Kolory znaczników
Punkt	Kolor	Położenie
L1	czerwony	między ciałami
L2	pomarańczowy	za mniejszym ciałem
L3	żółty	po przeciwnej stronie większego ciała
L4	zielony	wierzchołek trójkąta równobocznego (60° przed planetą)
L5	cyjan	wierzchołek trójkąta równobocznego (60° za planetą)
Okno główne
Start: otwiera widok 3D. Jeśli zapisałeś własny układ, otworzy się od razu jako wybrany.
Ustawienia: język i edytor własnego układu.
Wyjście: zamyka aplikację.
Ustawienia
Wybierz język (Polski / English / Deutsch). Napisy wszystkich okien zmieniają się od razu.
Ustaw liczbę ciał (2–8) i wpisz w tabeli nazwę, masę [kg] oraz odległość od środka [km]. Liczby można zapisywać jako 5.972e24 lub 5,972e24.
Zastosuj: stosuje układ w bieżącej sesji (okno Start go zobaczy).
Zapisz jako...: zapisuje układ i język do wybranego pliku .lgp. Możesz zapisać wiele plików pod różnymi nazwami.
Wczytaj...: wybierasz zapisany plik .lgp, a tabela i język wracają do zapisanych wartości.

Wymagania dla ciał: masa większa od zera, odległość większa od zera (dla ciała środkowego jest ustawiona na 0), odległość nie mniejsza niż granica Roche'a. Ciało o masie poniżej 10²⁰ kg może zostać dodane, ale nie dostanie punktów Lagrange'a (nie jest w równowadze hydrostatycznej).

Jak to działa

Układ liczony jest dla pary (m₁, m₂), gdzie m₁ to najcięższe ciało w środku, a każde kolejne ciało krąży wokół niego po orbicie kołowej. Parametr masowy to μ = m₂ / (m₁ + m₂).

L1, L2, L3 leżą na prostej łączącej ciała. Nie mają prostego wzoru, więc są wyznaczane metodą Newtona z równania równowagi sił grawitacji i odśrodkowej, w jednostkach bezwymiarowych (R = 1, G(m₁ + m₂) = 1). Wynik nie zależy od wybranych jednostek.
L4 i L5 tworzą z ciałami trójkąt równoboczny, więc wystarczy geometria.
Prędkość kątowa ciał pochodzi z III prawa Keplera dla orbity kołowej: ω = √(G(M + m) / R³).
Stabilność L4/L5 zależy od stosunku mas (warunek m₁/m₂ > 24,96).
Granica Roche'a jest oszacowana przybliżonym wzorem zależnym od mas ciał, więc to ostrzeżenie pomocnicze, a nie dokładny model fizyczny.

Rozmiary ciał na scenie są tylko wizualne (rzeczywiste promienie byłyby niewidoczne), a odległości są skalowane tak, by najdalsza orbita miała 12 jednostek sceny.

Technologie
C++20
Qt 6 (Widgets, OpenGL, OpenGLWidgets)
OpenGL 3.3 Core, własne shadery GLSL
GLM (pobierany automatycznie przez CMake)
CMake 3.16 lub nowszy
Budowanie

Wymagania: kompilator C++20, CMake, Qt 6 z modułami Widgets, OpenGL i OpenGLWidgets oraz dostęp do internetu przy pierwszej konfiguracji (pobranie GLM).

Qt Creator: otwórz CMakeLists.txt, wybierz zestaw Qt 6 i kliknij Build / Run.

Wiersz poleceń:

bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/ścieżka/do/Qt/6.x/<platforma>
cmake --build build

Na macOS używany jest OpenGL 3.3 Core Profile (ostrzeżenia o przestarzałym OpenGL są wyciszone).

Struktura projektu
Plik	Rola
main.cpp, main.h, mainframe.cpp	start aplikacji, okno główne (MainFrame)
SecondFrame.*	okno ustawień: język, edytor ciał, zapis i odczyt plików
StartFrame.*	okno z widokiem 3D i panelem bocznym
GLWidget.*	widok 3D (QOpenGLWidget): rysowanie, mysz, klawisze
Shader.h, Mesh.h	shadery GLSL oraz siatki (kula, linie)
Camera.h	kamera orbitalna
SpaceModel.*	model układu: ciała, orbity, czas, presety, sprawdzanie granicy Roche'a
Lagrange_system.*	obliczanie punktów Lagrange'a L1–L5
Translations.*	tłumaczenia PL / EN / DE i przełączanie języka
SettingsFile.*	zapis i odczyt ustawień (plik binarny .lgp)
RocheMessage.h	komunikat o ciałach za blisko środka
SpaceBackground.*	tło okna głównego (kosmos)
Style.h	czcionki interfejsu

Pliki ustawień zapisywane są domyślnie w folderze projektu: profiles/*.lgp (własne zapisy) oraz last.bin (ostatni stan, wczytywany przy starcie). Ścieżka projektu jest wkompilowywana przez CMake, a gdy folder nie istnieje (np. po skopiowaniu programu na inny komputer), używany jest katalog danych aplikacji.
