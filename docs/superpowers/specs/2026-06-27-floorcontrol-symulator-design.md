# Symulator FloorControl — dokument projektowy (spec)

Data: 2026-06-27
Status: zatwierdzony do planowania implementacji

## 1. Cel i zakres

Prosta konsolowa aplikacja w C++17 symulująca maszynę stanów kontroli prawa
głosu (FloorControl). Aplikacja czyta polecenia z pliku tekstowego (ścieżka
podawana jako argument wiersza poleceń), wykonuje przejścia stanów i wypisuje
wynik każdej operacji na standardowe wyjście. Błędy parsowania trafiają na
standardowe wyjście błędów i nie przerywają przetwarzania pliku.

Projekt budowany jest CMake, testowany jednostkowo GTest, tworzony w
metodologii TDD (RED → GREEN → REFACTOR).

Zakres tego zlecenia: **plan implementacyjny + kompilowalny szkielet** (struktura
katalogów, CMake, integracja GTest, stuby klas, dokumentacja). Implementację
logiki realizuje deweloper według planu.

## 2. Model dziedziny — maszyna stanów

Źródło prawdy: diagramy w `../diagramy/01-stany.mmd`, `02-transition.mmd`,
`03-petla.mmd`.

### Stany
- `IDLE` — floor wolny.
- `GRANTED` — floor trzyma „posiadacz" (zapamiętany identyfikator użytkownika).

### Zdarzenia (z pliku)
- `REQUEST <user>` — żądanie nadania floor.
- `RELEASE <user>` — zwolnienie floor.

### Wyniki przejść (`TransitionResult`)
- `GRANTED` — floor nadany.
- `DENIED` — żądanie odrzucone (floor zajęty).
- `RELEASED` — floor zwolniony.
- `ILLEGAL` — operacja nielegalna w danym stanie.

### Tabela przejść (kompletna)

| Stan wejściowy | Zdarzenie | Warunek            | Wynik    | Stan wyjściowy | Efekt na posiadacza |
|----------------|-----------|--------------------|----------|----------------|---------------------|
| IDLE           | REQUEST u | —                  | GRANTED  | GRANTED        | posiadacz = u       |
| IDLE           | RELEASE u | —                  | ILLEGAL  | IDLE           | bez zmian           |
| GRANTED        | REQUEST u | —                  | DENIED   | GRANTED        | bez zmian           |
| GRANTED        | RELEASE u | u == posiadacz     | RELEASED | IDLE           | posiadacz wyczyszczony |
| GRANTED        | RELEASE u | u != posiadacz     | ILLEGAL  | GRANTED        | bez zmian           |

Uwaga: w stanie GRANTED każde `REQUEST` (również od bieżącego posiadacza) daje
`DENIED` — floor jest już zajęty.

## 3. Architektura i podział na moduły

Czysta logika oddzielona od warstwy I/O, aby logika była w pełni testowalna
jednostkowo bez plików i strumieni.

```
fcFreestyle/
├── CMakeLists.txt              # top-level: C++17, find_package(GTest), enable_testing
├── README.md
├── docs/
│   ├── plan-implementacyjny.md          # szczegółowy plan TDD (osobny dokument)
│   └── superpowers/specs/<ten plik>
├── src/                        # czysta logika → biblioteka floorcontrol_lib
│   ├── types.hpp               # enum State, Event, TransitionResult
│   ├── FloorControl.hpp        # maszyna stanów — czysta logika
│   └── FloorControl.cpp
├── app/                        # warstwa CLI (aplikacja konsolowa)
│   ├── CommandParser.hpp       # parsowanie linii → (Event, user) + walidacja
│   ├── CommandParser.cpp
│   └── main.cpp                # warstwa I/O
└── tests/
    ├── CMakeLists.txt
    ├── FloorControlTest.cpp
    └── CommandParserTest.cpp
```

### Jednostki (jedna odpowiedzialność każda)

**`FloorControl`** — przechowuje stan (`IDLE`/`GRANTED`) oraz identyfikator
posiadacza. Publiczne API:
- `TransitionResult handle(Event event, const std::string& user)` — wykonuje
  przejście wg tabeli, aktualizuje stan wewnętrzny, zwraca wynik.
- `State state() const` — podgląd stanu (dla testów/diagnostyki).
- `const std::string& holder() const` — podgląd posiadacza.

Brak jakiegokolwiek I/O.

**`CommandParser`** — należy do warstwy CLI (`app/`), nie do biblioteki.
Zamienia pojedynczą linię tekstu na polecenie lub błąd:
- `ParseResult parse(const std::string& line) const`.

`ParseResult` (C++17, bez dodatkowych zależności):
```cpp
struct ParseResult {
    enum class Status { Ok, Empty, UnknownCommand, MissingUser, ExtraTokens };
    Status status;
    Event event;          // ważne tylko gdy status == Ok
    std::string user;     // ważne tylko gdy status == Ok
};
```
- `Empty` → linia pomijana, brak wyjścia, brak błędu.
- `Ok` → przekazujemy do `FloorControl` i wypisujemy wynik.
- pozostałe → komunikat na stderr, przetwarzanie pliku kontynuowane.

**`main`** — spina całość: walidacja argumentu, otwarcie pliku, pętla po
liniach (wg `03-petla.mmd`), wywołanie parsera i `FloorControl`, wypisanie
wyniku na stdout / błędów na stderr.

### Biblioteka
Do biblioteki statycznej `floorcontrol_lib` trafia **wyłącznie** czysta maszyna
stanów (`FloorControl` + `types.hpp`). Parser i `main` należą do warstwy CLI
(`app/`) i **nie** są częścią biblioteki.

Linkowanie:
- Cel wykonywalny `floorcontrol` (`app/main.cpp` + `app/CommandParser.cpp`)
  linkuje `floorcontrol_lib`.
- `FloorControlTest` linkuje `floorcontrol_lib`.
- `CommandParserTest` kompiluje `app/CommandParser.cpp` bezpośrednio do celu
  testowego (parser nie jest w bibliotece). Cel testowy **nie** kompiluje
  `app/main.cpp`.

## 4. Parsowanie i format wejścia/wyjścia

### Wejście
- Ścieżka do pliku jako argument: `./floorcontrol commands.txt`.
- Brak argumentu lub nieotwieralny plik → komunikat na stderr i niezerowy kod
  wyjścia.
- Plik czytany linia po linii.

### Reguły parsowania linii
- Pusta linia lub same białe znaki → pomijana (status `Empty`).
- Tokenizacja po białych znakach.
- Token 1 = komenda, **case-insensitive** (`request`, `REQUEST`, `ReQuEsT`
  równoważne). Normalizacja do `Event`.
- Token 2 = identyfikator użytkownika (zachowany w oryginalnej wielkości liter).
- Brak tokenu 2 → status `MissingUser` (błąd na stderr: „brak użytkownika").
- Komenda spoza zbioru {REQUEST, RELEASE} → status `UnknownCommand` (błąd na
  stderr: „nieznane zdarzenie").
- Więcej niż 2 tokeny → status `ExtraTokens` (błąd na stderr: „nadmiarowe
  tokeny").

### Wyjście (stdout)
Jedna linia na poprawnie sparsowane polecenie, format: `<WYNIK> <user>`.

Przykład:
```
GRANTED u1
DENIED u2
RELEASED u1
ILLEGAL u3
```

### Błędy (stderr)
Czytelny komunikat z treścią problemu i (opcjonalnie) numerem linii. Błędy
parsowania nie przerywają pętli — przetwarzanie trwa do końca pliku.

## 5. Strategia testów (TDD)

Kolejność: najpierw czysta logika, potem parser, na końcu spięcie I/O.

### `FloorControlTest` (każda krawędź tabeli przejść jako osobny test)
- IDLE + REQUEST → GRANTED; stan = GRANTED; posiadacz ustawiony.
- IDLE + RELEASE → ILLEGAL; stan bez zmian.
- GRANTED + REQUEST (inny user) → DENIED; stan i posiadacz bez zmian.
- GRANTED + REQUEST (ten sam user) → DENIED; stan bez zmian.
- GRANTED + RELEASE (posiadacz) → RELEASED; stan = IDLE.
- GRANTED + RELEASE (nie-posiadacz) → ILLEGAL; stan bez zmian.
- Sekwencja: REQUEST u1 → RELEASE u1 → REQUEST u2 (poprawny cykl ponownego
  nadania).

### `CommandParserTest`
- Linia pusta i same białe znaki → `Empty`.
- `request u1`, `REQUEST u1`, `ReQuEsT u1` → `Ok`, Event = REQUEST (case-insensitive).
- `release u1` → `Ok`, Event = RELEASE.
- `REQUEST` (brak usera) → `MissingUser`.
- `FOO u1` → `UnknownCommand`.
- `REQUEST u1 extra` → `ExtraTokens`.

### Test integracyjny (opcjonalny, ujęty w planie)
Plik wejściowy → przechwycenie stdout/stderr → porównanie z oczekiwanym
wynikiem.

## 6. Build i narzędzia

- CMake (top-level), standard **C++17** wymuszony.
- `find_package(GTest REQUIRED)` — GTest z systemu.
- `enable_testing()` + `add_subdirectory(tests)`. `FloorControlTest` linkuje
  `GTest::gtest_main` + `floorcontrol_lib`; `CommandParserTest` linkuje
  `GTest::gtest_main` i kompiluje `app/CommandParser.cpp`. Uruchamianie przez
  `ctest`.
- Flagi ostrzeżeń: `-Wall -Wextra`.

## 7. Szkielet startowy

Dostarczany szkielet jest **kompilowalny**, ale logika celowo niezaimplementowana
(stuby: zwracają wartość domyślną lub rzucają `std::logic_error("not
implemented")`). Dzięki temu deweloper od razu wchodzi w fazę RED: testy się
kompilują i linkują, ale failują do czasu napisania implementacji.

## 8. Decyzje (potwierdzone)

- Dostawa: plan + szkielet (logikę pisze deweloper w TDD).
- Wejście: ścieżka pliku jako argument wiersza poleceń.
- GTest: `find_package` (z systemu).
- Komenda: case-insensitive.
- Nadmiarowe tokeny: błąd (stderr).

## 9. Poza zakresem (YAGNI)

- Brak wielu jednoczesnych floorów / kolejek żądań.
- Brak konfiguracji, trybu interaktywnego, sieci.
- Brak persystencji stanu między uruchomieniami.
