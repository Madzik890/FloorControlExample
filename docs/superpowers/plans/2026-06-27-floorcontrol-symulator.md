# Symulator FloorControl — plan implementacyjny

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Zbudować konsolową aplikację C++17 symulującą maszynę stanów FloorControl (IDLE/GRANTED) sterowaną poleceniami REQUEST/RELEASE wczytywanymi z pliku.

**Architecture:** Czysta logika maszyny stanów (`FloorControl`) w bibliotece statycznej `floorcontrol_lib`, oddzielona od warstwy CLI (`CommandParser` + `main`) w katalogu `app/`. Testy GTest: `FloorControlTest` linkuje bibliotekę, `CommandParserTest` kompiluje `app/CommandParser.cpp` bezpośrednio. Build: CMake + `find_package(GTest)` + `ctest`.

**Tech Stack:** C++17, CMake (≥3.14), GoogleTest (z systemu, `find_package`), `ctest`.

## Global Constraints

- Standard **C++17** wymuszony (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_EXTENSIONS OFF`).
- Flagi ostrzeżeń: `-Wall -Wextra`.
- Logika maszyny stanów (`FloorControl`) **bez żadnego I/O** (brak `iostream`, `fstream`).
- `CommandParser` i `main` należą do `app/`, **nie** do `floorcontrol_lib`.
- Komendy **case-insensitive**; nadmiarowe tokeny = **błąd** na stderr.
- Błędy parsowania trafiają na **stderr** i **nie** przerywają przetwarzania pliku.
- Format stdout: `<WYNIK> <user>`, jedna linia na poprawne polecenie.
- Wejście: ścieżka pliku jako **jedyny** argument wiersza poleceń.
- Wszystkie nazwy typów w przestrzeni nazw `fc`.

**Uwaga o git:** katalog projektu nie jest jeszcze repozytorium git. Jeśli chcesz wykonywać kroki „Commit", najpierw uruchom `git init`. Commity wykonujesz samodzielnie (`git add` przygotowuje zmiany; `git commit` należy do Ciebie).

**Uwaga o build:** kompilacja zgodnie z Twoim środowiskiem odbywa się w kontenerze. Przykładowe komendy konfiguracji/buildu/testów:
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## Struktura plików

| Plik | Odpowiedzialność |
|------|------------------|
| `CMakeLists.txt` | Top-level: standard C++17, biblioteka, aplikacja, `enable_testing`, podkatalog testów. |
| `src/types.hpp` | Enumy `State`, `Event`, `TransitionResult` (namespace `fc`). |
| `src/FloorControl.hpp` | Deklaracja klasy `FloorControl` (czysta logika). |
| `src/FloorControl.cpp` | Implementacja przejść maszyny stanów. |
| `app/CommandParser.hpp` | Deklaracja `ParseResult` i klasy `CommandParser`. |
| `app/CommandParser.cpp` | Implementacja parsowania linii. |
| `app/main.cpp` | Warstwa I/O: argument, pętla po pliku, wypisanie wyniku/błędów. |
| `tests/CMakeLists.txt` | Cele testowe i `gtest_discover_tests`. |
| `tests/FloorControlTest.cpp` | Testy maszyny stanów. |
| `tests/CommandParserTest.cpp` | Testy parsera. |
| `README.md` | Krótka instrukcja budowania i uruchamiania. |

---

## Task 1: Szkielet projektu i system budowania

Cel: kompilowalny szkielet z działającą integracją GTest. Logika celowo niezaimplementowana (stuby rzucają `std::logic_error`), ale projekt się konfiguruje, buduje i `ctest` przechodzi „smoke test" sprawdzający stan początkowy (nie wołający stuba).

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/types.hpp`
- Create: `src/FloorControl.hpp`
- Create: `src/FloorControl.cpp`
- Create: `app/CommandParser.hpp`
- Create: `app/CommandParser.cpp`
- Create: `app/main.cpp`
- Create: `tests/CMakeLists.txt`
- Create: `tests/FloorControlTest.cpp`
- Create: `tests/CommandParserTest.cpp`
- Create: `README.md`

**Interfaces:**
- Produces:
  - `fc::State { IDLE, GRANTED }`
  - `fc::Event { REQUEST, RELEASE }`
  - `fc::TransitionResult { GRANTED, DENIED, RELEASED, ILLEGAL }`
  - `fc::FloorControl::handle(Event, const std::string&) -> TransitionResult`
  - `fc::FloorControl::state() const noexcept -> State`
  - `fc::FloorControl::holder() const noexcept -> const std::string&`
  - `fc::ParseResult { Status status; Event event; std::string user; }` ze `Status { Ok, Empty, UnknownCommand, MissingUser, ExtraTokens }`
  - `fc::CommandParser::parse(const std::string&) const -> ParseResult`

- [ ] **Step 1: Utwórz `src/types.hpp`**

```cpp
#pragma once

namespace fc {

enum class State { IDLE, GRANTED };
enum class Event { REQUEST, RELEASE };
enum class TransitionResult { GRANTED, DENIED, RELEASED, ILLEGAL };

}  // namespace fc
```

- [ ] **Step 2: Utwórz `src/FloorControl.hpp`**

```cpp
#pragma once

#include <string>

#include "types.hpp"

namespace fc {

// Maszyna stanów kontroli prawa głosu. Czysta logika — bez I/O.
class FloorControl {
public:
    // Wykonuje przejście wg tabeli stanów, aktualizuje stan wewnętrzny
    // i zwraca wynik operacji.
    TransitionResult handle(Event event, const std::string& user);

    State state() const noexcept { return state_; }
    const std::string& holder() const noexcept { return holder_; }

private:
    State state_ = State::IDLE;
    std::string holder_;
};

}  // namespace fc
```

- [ ] **Step 3: Utwórz `src/FloorControl.cpp` (stub)**

```cpp
#include "FloorControl.hpp"

#include <stdexcept>

namespace fc {

TransitionResult FloorControl::handle(Event /*event*/, const std::string& /*user*/) {
    throw std::logic_error("FloorControl::handle not implemented");
}

}  // namespace fc
```

- [ ] **Step 4: Utwórz `app/CommandParser.hpp`**

```cpp
#pragma once

#include <string>

#include "types.hpp"

namespace fc {

// Wynik parsowania jednej linii wejścia.
struct ParseResult {
    enum class Status { Ok, Empty, UnknownCommand, MissingUser, ExtraTokens };

    Status status = Status::Empty;
    Event event = Event::REQUEST;  // ważne tylko gdy status == Ok
    std::string user;              // ważne tylko gdy status == Ok
};

// Parsuje pojedynczą linię tekstu na polecenie lub błąd. Bez I/O.
class CommandParser {
public:
    ParseResult parse(const std::string& line) const;
};

}  // namespace fc
```

- [ ] **Step 5: Utwórz `app/CommandParser.cpp` (stub)**

```cpp
#include "CommandParser.hpp"

#include <stdexcept>

namespace fc {

ParseResult CommandParser::parse(const std::string& /*line*/) const {
    throw std::logic_error("CommandParser::parse not implemented");
}

}  // namespace fc
```

- [ ] **Step 6: Utwórz `app/main.cpp` (stub kompilowalny)**

```cpp
#include <iostream>

#include "CommandParser.hpp"
#include "FloorControl.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Uzycie: " << (argc > 0 ? argv[0] : "floorcontrol")
                  << " <plik_polecen>\n";
        return 1;
    }
    std::cerr << "main: not implemented\n";
    return 0;
}
```

- [ ] **Step 7: Utwórz `tests/FloorControlTest.cpp` (smoke test)**

```cpp
#include <gtest/gtest.h>

#include "FloorControl.hpp"

using fc::FloorControl;
using fc::State;

TEST(FloorControl, StanPoczatkowyToIdle) {
    FloorControl floor;
    EXPECT_EQ(floor.state(), State::IDLE);
    EXPECT_TRUE(floor.holder().empty());
}
```

- [ ] **Step 8: Utwórz `tests/CommandParserTest.cpp` (smoke test)**

```cpp
#include <gtest/gtest.h>

#include "CommandParser.hpp"

TEST(CommandParser, MoznaUtworzycInstancje) {
    fc::CommandParser parser;
    (void)parser;
    SUCCEED();
}
```

- [ ] **Step 9: Utwórz `tests/CMakeLists.txt`**

```cmake
find_package(GTest REQUIRED)
include(GoogleTest)

# Test maszyny stanów — linkuje bibliotekę czystej logiki.
add_executable(FloorControlTest FloorControlTest.cpp)
target_link_libraries(FloorControlTest PRIVATE floorcontrol_lib GTest::gtest_main)
gtest_discover_tests(FloorControlTest)

# Test parsera — kompiluje CommandParser.cpp bezpośrednio (parser nie jest
# częścią biblioteki). Cel testowy NIE kompiluje main.cpp.
add_executable(CommandParserTest
    CommandParserTest.cpp
    ${CMAKE_SOURCE_DIR}/app/CommandParser.cpp
)
target_include_directories(CommandParserTest PRIVATE
    ${CMAKE_SOURCE_DIR}/app
    ${CMAKE_SOURCE_DIR}/src
)
target_link_libraries(CommandParserTest PRIVATE GTest::gtest_main)
gtest_discover_tests(CommandParserTest)
```

- [ ] **Step 10: Utwórz `CMakeLists.txt` (top-level)**

```cmake
cmake_minimum_required(VERSION 3.14)
project(floorcontrol LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra)

# --- Biblioteka czystej logiki (bez I/O) ---
add_library(floorcontrol_lib STATIC
    src/FloorControl.cpp
)
target_include_directories(floorcontrol_lib PUBLIC src)

# --- Aplikacja CLI ---
add_executable(floorcontrol
    app/main.cpp
    app/CommandParser.cpp
)
target_include_directories(floorcontrol PRIVATE app)
target_link_libraries(floorcontrol PRIVATE floorcontrol_lib)

# --- Testy ---
enable_testing()
add_subdirectory(tests)
```

- [ ] **Step 11: Utwórz `README.md`**

```markdown
# Symulator FloorControl

Konsolowa aplikacja C++17 symulująca maszynę stanów kontroli prawa głosu.

## Budowanie

    cmake -S . -B build
    cmake --build build

## Uruchamianie

    ./build/floorcontrol commands.txt

Każda poprawna linia (`REQUEST <user>` / `RELEASE <user>`) generuje linię
wyniku na stdout w formacie `<WYNIK> <user>`. Błędy parsowania trafiają na
stderr i nie przerywają przetwarzania pliku.

## Testy

    ctest --test-dir build --output-on-failure
```

- [ ] **Step 12: Skonfiguruj i zbuduj projekt**

Run: `cmake -S . -B build && cmake --build build`
Expected: konfiguracja i build kończą się sukcesem (GTest znaleziony, brak błędów kompilacji).

- [ ] **Step 13: Uruchom testy (smoke)**

Run: `ctest --test-dir build --output-on-failure`
Expected: PASS — `FloorControl.StanPoczatkowyToIdle` oraz `CommandParser.MoznaUtworzycInstancje` przechodzą.

- [ ] **Step 14: Commit**

```bash
git add CMakeLists.txt src/ app/ tests/ README.md
git commit -m "Szkielet projektu FloorControl: CMake, GTest, stuby"
```

---

## Task 2: Maszyna stanów FloorControl (TDD)

Cel: zaimplementować wszystkie przejścia z tabeli stanów, każde napędzone testem (RED → GREEN). Implementacja narasta — kolejne testy dodajemy przed rozszerzeniem `handle`.

**Files:**
- Modify: `tests/FloorControlTest.cpp`
- Modify: `src/FloorControl.cpp`

**Interfaces:**
- Consumes: `fc::FloorControl::handle`, `state()`, `holder()` (z Task 1).
- Produces: w pełni działająca `FloorControl::handle` realizująca tabelę przejść.

Tabela przejść (źródło prawdy):

| Stan | Zdarzenie | Warunek | Wynik | Stan wyj. |
|------|-----------|---------|-------|-----------|
| IDLE | REQUEST u | — | GRANTED | GRANTED (posiadacz=u) |
| IDLE | RELEASE u | — | ILLEGAL | IDLE |
| GRANTED | REQUEST u | — | DENIED | GRANTED |
| GRANTED | RELEASE u | u==posiadacz | RELEASED | IDLE |
| GRANTED | RELEASE u | u!=posiadacz | ILLEGAL | GRANTED |

- [ ] **Step 1: Dodaj test — IDLE + REQUEST → GRANTED**

Dopisz do `tests/FloorControlTest.cpp` (pod istniejącym smoke testem). Dodaj też potrzebne `using`:

```cpp
using fc::Event;
using fc::TransitionResult;

TEST(FloorControl, IdleRequestNadajeFloor) {
    FloorControl floor;

    const auto result = floor.handle(Event::REQUEST, "u1");

    EXPECT_EQ(result, TransitionResult::GRANTED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}
```

- [ ] **Step 2: Uruchom test — oczekuj porażki**

Run: `ctest --test-dir build -R FloorControl.IdleRequestNadajeFloor --output-on-failure`
Expected: FAIL — `handle` rzuca `std::logic_error("FloorControl::handle not implemented")`.

- [ ] **Step 3: Zaimplementuj gałąź IDLE w `src/FloorControl.cpp`**

Zastąp całą treść `src/FloorControl.cpp`:

```cpp
#include "FloorControl.hpp"

namespace fc {

TransitionResult FloorControl::handle(Event event, const std::string& user) {
    if (state_ == State::IDLE) {
        if (event == Event::REQUEST) {
            state_ = State::GRANTED;
            holder_ = user;
            return TransitionResult::GRANTED;
        }
        return TransitionResult::ILLEGAL;  // RELEASE w IDLE
    }
    return TransitionResult::ILLEGAL;  // GRANTED — uzupełnimy w kolejnych krokach
}

}  // namespace fc
```

- [ ] **Step 4: Uruchom test — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R FloorControl.IdleRequestNadajeFloor --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Dodaj test — IDLE + RELEASE → ILLEGAL**

```cpp
TEST(FloorControl, IdleReleaseJestNielegalne) {
    FloorControl floor;

    const auto result = floor.handle(Event::RELEASE, "u1");

    EXPECT_EQ(result, TransitionResult::ILLEGAL);
    EXPECT_EQ(floor.state(), State::IDLE);
    EXPECT_TRUE(floor.holder().empty());
}
```

- [ ] **Step 6: Uruchom test — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R FloorControl.IdleReleaseJestNielegalne --output-on-failure`
Expected: PASS (gałąź IDLE/RELEASE już obsłużona w Step 3).

- [ ] **Step 7: Dodaj test — GRANTED + REQUEST → DENIED**

```cpp
TEST(FloorControl, GrantedRequestJestOdrzucane) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");  // przejście do GRANTED

    const auto result = floor.handle(Event::REQUEST, "u2");

    EXPECT_EQ(result, TransitionResult::DENIED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}
```

- [ ] **Step 8: Uruchom test — oczekuj porażki**

Run: `cmake --build build && ctest --test-dir build -R FloorControl.GrantedRequestJestOdrzucane --output-on-failure`
Expected: FAIL — bieżąca gałąź GRANTED zwraca ILLEGAL zamiast DENIED.

- [ ] **Step 9: Rozszerz gałąź GRANTED o REQUEST w `src/FloorControl.cpp`**

Zastąp całą treść `src/FloorControl.cpp`:

```cpp
#include "FloorControl.hpp"

namespace fc {

TransitionResult FloorControl::handle(Event event, const std::string& user) {
    if (state_ == State::IDLE) {
        if (event == Event::REQUEST) {
            state_ = State::GRANTED;
            holder_ = user;
            return TransitionResult::GRANTED;
        }
        return TransitionResult::ILLEGAL;  // RELEASE w IDLE
    }

    // state_ == State::GRANTED
    if (event == Event::REQUEST) {
        return TransitionResult::DENIED;  // floor zajęty
    }
    return TransitionResult::ILLEGAL;  // RELEASE — warunek posiadacza w kolejnych krokach
}

}  // namespace fc
```

- [ ] **Step 10: Uruchom test — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R FloorControl.GrantedRequestJestOdrzucane --output-on-failure`
Expected: PASS.

- [ ] **Step 11: Dodaj test — GRANTED + RELEASE (posiadacz) → RELEASED**

```cpp
TEST(FloorControl, GrantedReleasePrzezPosiadaczaZwalniaFloor) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");

    const auto result = floor.handle(Event::RELEASE, "u1");

    EXPECT_EQ(result, TransitionResult::RELEASED);
    EXPECT_EQ(floor.state(), State::IDLE);
    EXPECT_TRUE(floor.holder().empty());
}
```

- [ ] **Step 12: Uruchom test — oczekuj porażki**

Run: `cmake --build build && ctest --test-dir build -R FloorControl.GrantedReleasePrzezPosiadaczaZwalniaFloor --output-on-failure`
Expected: FAIL — gałąź GRANTED/RELEASE zwraca ILLEGAL zamiast RELEASED.

- [ ] **Step 13: Dodaj test — GRANTED + RELEASE (nie-posiadacz) → ILLEGAL**

```cpp
TEST(FloorControl, GrantedReleasePrzezNiePosiadaczaJestNielegalne) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");

    const auto result = floor.handle(Event::RELEASE, "u2");

    EXPECT_EQ(result, TransitionResult::ILLEGAL);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}
```

- [ ] **Step 14: Uruchom test — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R FloorControl.GrantedReleasePrzezNiePosiadaczaJestNielegalne --output-on-failure`
Expected: PASS (bieżąca gałąź GRANTED/RELEASE zwraca ILLEGAL dla każdego usera, więc dla nie-posiadacza już jest poprawnie).

- [ ] **Step 15: Zaimplementuj warunek posiadacza w `src/FloorControl.cpp`**

Zastąp całą treść `src/FloorControl.cpp` (pełna implementacja):

```cpp
#include "FloorControl.hpp"

namespace fc {

TransitionResult FloorControl::handle(Event event, const std::string& user) {
    if (state_ == State::IDLE) {
        if (event == Event::REQUEST) {
            state_ = State::GRANTED;
            holder_ = user;
            return TransitionResult::GRANTED;
        }
        return TransitionResult::ILLEGAL;  // RELEASE w IDLE
    }

    // state_ == State::GRANTED
    if (event == Event::REQUEST) {
        return TransitionResult::DENIED;  // floor zajęty
    }

    // RELEASE w GRANTED
    if (user == holder_) {
        state_ = State::IDLE;
        holder_.clear();
        return TransitionResult::RELEASED;
    }
    return TransitionResult::ILLEGAL;  // RELEASE od nie-posiadacza
}

}  // namespace fc
```

- [ ] **Step 16: Uruchom oba testy RELEASE — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R "FloorControl.GrantedRelease" --output-on-failure`
Expected: PASS — oba (posiadacz → RELEASED, nie-posiadacz → ILLEGAL).

- [ ] **Step 17: Dodaj test sekwencji — pełny cykl ponownego nadania**

```cpp
TEST(FloorControl, SekwencjaRequestReleaseRequest) {
    FloorControl floor;

    EXPECT_EQ(floor.handle(Event::REQUEST, "u1"), TransitionResult::GRANTED);
    EXPECT_EQ(floor.handle(Event::RELEASE, "u1"), TransitionResult::RELEASED);
    EXPECT_EQ(floor.state(), State::IDLE);

    EXPECT_EQ(floor.handle(Event::REQUEST, "u2"), TransitionResult::GRANTED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u2");
}
```

- [ ] **Step 18: Uruchom cały zestaw FloorControl — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R FloorControl --output-on-failure`
Expected: PASS — wszystkie testy maszyny stanów przechodzą.

- [ ] **Step 19: Commit**

```bash
git add tests/FloorControlTest.cpp src/FloorControl.cpp
git commit -m "Maszyna stanow FloorControl: pelna tabela przejsc (TDD)"
```

---

## Task 3: Parser poleceń CommandParser (TDD)

Cel: zaimplementować parsowanie linii z walidacją, napędzane testami. Komenda case-insensitive; nadmiarowe tokeny = błąd.

**Files:**
- Modify: `tests/CommandParserTest.cpp`
- Modify: `app/CommandParser.cpp`

**Interfaces:**
- Consumes: `fc::CommandParser::parse`, `fc::ParseResult` (z Task 1).
- Produces: w pełni działająca `CommandParser::parse` zwracająca poprawny `ParseResult::Status` dla każdego przypadku.

Reguły:
- pusta / białe znaki → `Empty`
- token1 case-insensitive `REQUEST`/`RELEASE`; inaczej → `UnknownCommand`
- brak token2 → `MissingUser`
- >2 tokeny → `ExtraTokens`
- dokładnie `<komenda> <user>` → `Ok` (user w oryginalnej wielkości liter)

- [ ] **Step 1: Zastąp smoke test pierwszym realnym testem — pusta linia → Empty**

Zastąp całą treść `tests/CommandParserTest.cpp`:

```cpp
#include <gtest/gtest.h>

#include "CommandParser.hpp"

using fc::CommandParser;
using fc::Event;
using fc::ParseResult;

TEST(CommandParser, PustaLiniaToEmpty) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("").status, ParseResult::Status::Empty);
}

TEST(CommandParser, SameBialeZnakiToEmpty) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("   \t  ").status, ParseResult::Status::Empty);
}
```

- [ ] **Step 2: Uruchom testy — oczekuj porażki**

Run: `cmake --build build && ctest --test-dir build -R CommandParser --output-on-failure`
Expected: FAIL — `parse` rzuca `std::logic_error("CommandParser::parse not implemented")`.

- [ ] **Step 3: Zaimplementuj tokenizację i przypadek Empty w `app/CommandParser.cpp`**

Zastąp całą treść `app/CommandParser.cpp`:

```cpp
#include "CommandParser.hpp"

#include <sstream>
#include <vector>

namespace fc {

ParseResult CommandParser::parse(const std::string& line) const {
    std::istringstream iss(line);
    std::vector<std::string> tokens;
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }

    ParseResult result;
    if (tokens.empty()) {
        result.status = ParseResult::Status::Empty;
        return result;
    }

    // Dalsze przypadki uzupełnimy w kolejnych krokach.
    result.status = ParseResult::Status::UnknownCommand;
    return result;
}

}  // namespace fc
```

- [ ] **Step 4: Uruchom testy — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R "CommandParser.PustaLinia|CommandParser.SameBialeZnaki" --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Dodaj testy — poprawne polecenia i case-insensitivity**

Dopisz do `tests/CommandParserTest.cpp`:

```cpp
TEST(CommandParser, PoprawnyRequest) {
    CommandParser parser;
    const auto r = parser.parse("REQUEST u1");
    EXPECT_EQ(r.status, ParseResult::Status::Ok);
    EXPECT_EQ(r.event, Event::REQUEST);
    EXPECT_EQ(r.user, "u1");
}

TEST(CommandParser, PoprawnyRelease) {
    CommandParser parser;
    const auto r = parser.parse("RELEASE u1");
    EXPECT_EQ(r.status, ParseResult::Status::Ok);
    EXPECT_EQ(r.event, Event::RELEASE);
    EXPECT_EQ(r.user, "u1");
}

TEST(CommandParser, KomendaJestCaseInsensitive) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("request u1").event, Event::REQUEST);
    EXPECT_EQ(parser.parse("ReQuEsT u1").event, Event::REQUEST);
    EXPECT_EQ(parser.parse("release u1").event, Event::RELEASE);
    EXPECT_EQ(parser.parse("request u1").status, ParseResult::Status::Ok);
}

TEST(CommandParser, UserZachowujeWielkoscLiter) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("REQUEST User_A").user, "User_A");
}
```

- [ ] **Step 6: Uruchom testy — oczekuj porażki**

Run: `cmake --build build && ctest --test-dir build -R "CommandParser.Poprawny|CommandParser.Komenda|CommandParser.User" --output-on-failure`
Expected: FAIL — `parse` zwraca `UnknownCommand` dla każdej niepustej linii.

- [ ] **Step 7: Zaimplementuj rozpoznanie komendy (case-insensitive) i przypadek Ok**

Zastąp całą treść `app/CommandParser.cpp`:

```cpp
#include "CommandParser.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <vector>

namespace fc {
namespace {

std::string toUpper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

}  // namespace

ParseResult CommandParser::parse(const std::string& line) const {
    std::istringstream iss(line);
    std::vector<std::string> tokens;
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }

    ParseResult result;
    if (tokens.empty()) {
        result.status = ParseResult::Status::Empty;
        return result;
    }

    const std::string command = toUpper(tokens[0]);
    Event event;
    if (command == "REQUEST") {
        event = Event::REQUEST;
    } else if (command == "RELEASE") {
        event = Event::RELEASE;
    } else {
        result.status = ParseResult::Status::UnknownCommand;
        return result;
    }

    result.status = ParseResult::Status::Ok;
    result.event = event;
    result.user = tokens[1];  // walidacja liczby tokenów w kolejnych krokach
    return result;
}

}  // namespace fc
```

> Uwaga: ten krok zakłada istnienie `tokens[1]`. Przypadek braku użytkownika dodajemy w kolejnym kroku — testy z poprawnymi poleceniami mają 2 tokeny, więc są bezpieczne.

- [ ] **Step 8: Uruchom testy poprawnych poleceń — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R "CommandParser.Poprawny|CommandParser.Komenda|CommandParser.User" --output-on-failure`
Expected: PASS.

- [ ] **Step 9: Dodaj testy walidacji — UnknownCommand, MissingUser, ExtraTokens**

Dopisz do `tests/CommandParserTest.cpp`:

```cpp
TEST(CommandParser, NieznanaKomendaToUnknownCommand) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("FOO u1").status, ParseResult::Status::UnknownCommand);
}

TEST(CommandParser, BrakUzytkownikaToMissingUser) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("REQUEST").status, ParseResult::Status::MissingUser);
    EXPECT_EQ(parser.parse("release").status, ParseResult::Status::MissingUser);
}

TEST(CommandParser, NadmiaroweTokenyToExtraTokens) {
    CommandParser parser;
    EXPECT_EQ(parser.parse("REQUEST u1 extra").status,
              ParseResult::Status::ExtraTokens);
}
```

- [ ] **Step 10: Uruchom testy walidacji — oczekuj porażki**

Run: `cmake --build build && ctest --test-dir build -R "CommandParser.BrakUzytkownika|CommandParser.NadmiaroweTokeny" --output-on-failure`
Expected: FAIL — `MissingUser` i `ExtraTokens` nie są jeszcze zwracane (a `REQUEST` bez usera może nawet czytać `tokens[1]` poza zakresem).

- [ ] **Step 11: Dodaj walidację liczby tokenów w `app/CommandParser.cpp`**

W funkcji `parse`, po rozpoznaniu komendy a przed ustawieniem `Status::Ok`, wstaw kontrolę liczby tokenów. Zastąp fragment:

```cpp
    } else {
        result.status = ParseResult::Status::UnknownCommand;
        return result;
    }

    result.status = ParseResult::Status::Ok;
    result.event = event;
    result.user = tokens[1];  // walidacja liczby tokenów w kolejnych krokach
    return result;
```

na:

```cpp
    } else {
        result.status = ParseResult::Status::UnknownCommand;
        return result;
    }

    if (tokens.size() < 2) {
        result.status = ParseResult::Status::MissingUser;
        return result;
    }
    if (tokens.size() > 2) {
        result.status = ParseResult::Status::ExtraTokens;
        return result;
    }

    result.status = ParseResult::Status::Ok;
    result.event = event;
    result.user = tokens[1];
    return result;
```

- [ ] **Step 12: Uruchom cały zestaw CommandParser — oczekuj sukcesu**

Run: `cmake --build build && ctest --test-dir build -R CommandParser --output-on-failure`
Expected: PASS — wszystkie testy parsera przechodzą.

- [ ] **Step 13: Commit**

```bash
git add tests/CommandParserTest.cpp app/CommandParser.cpp
git commit -m "Parser polecen CommandParser: walidacja i case-insensitivity (TDD)"
```

---

## Task 4: Warstwa I/O i spięcie aplikacji

Cel: zaimplementować `main` zgodnie z pętlą z diagramu `03-petla.mmd` i zweryfikować całość testem integracyjnym na realnym pliku.

**Files:**
- Modify: `app/main.cpp`
- Create: `examples/commands.txt` (przykładowe wejście do ręcznej weryfikacji)

**Interfaces:**
- Consumes: `fc::FloorControl::handle`, `fc::CommandParser::parse`, `fc::ParseResult` (z Task 1–3).
- Produces: działający plik wykonywalny `floorcontrol`.

- [ ] **Step 1: Zaimplementuj `app/main.cpp`**

Zastąp całą treść `app/main.cpp`:

```cpp
#include <cstddef>
#include <fstream>
#include <iostream>
#include <string>

#include "CommandParser.hpp"
#include "FloorControl.hpp"

namespace {

const char* toString(fc::TransitionResult result) {
    switch (result) {
        case fc::TransitionResult::GRANTED:  return "GRANTED";
        case fc::TransitionResult::DENIED:   return "DENIED";
        case fc::TransitionResult::RELEASED: return "RELEASED";
        case fc::TransitionResult::ILLEGAL:  return "ILLEGAL";
    }
    return "ILLEGAL";  // nieosiągalne
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Uzycie: " << (argc > 0 ? argv[0] : "floorcontrol")
                  << " <plik_polecen>\n";
        return 1;
    }

    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "Nie mozna otworzyc pliku: " << argv[1] << "\n";
        return 1;
    }

    fc::FloorControl floor;
    fc::CommandParser parser;
    std::string line;
    std::size_t lineNo = 0;

    while (std::getline(input, line)) {
        ++lineNo;
        const fc::ParseResult parsed = parser.parse(line);
        using Status = fc::ParseResult::Status;
        switch (parsed.status) {
            case Status::Empty:
                break;
            case Status::UnknownCommand:
                std::cerr << "Linia " << lineNo << ": nieznane zdarzenie\n";
                break;
            case Status::MissingUser:
                std::cerr << "Linia " << lineNo << ": brak uzytkownika\n";
                break;
            case Status::ExtraTokens:
                std::cerr << "Linia " << lineNo << ": nadmiarowe tokeny\n";
                break;
            case Status::Ok: {
                const fc::TransitionResult result =
                    floor.handle(parsed.event, parsed.user);
                std::cout << toString(result) << ' ' << parsed.user << '\n';
                break;
            }
        }
    }

    return 0;
}
```

- [ ] **Step 2: Zbuduj aplikację**

Run: `cmake --build build`
Expected: build kończy się sukcesem, powstaje `build/floorcontrol`.

- [ ] **Step 3: Utwórz przykładowy plik `examples/commands.txt`**

```text
REQUEST u1
REQUEST u2
RELEASE u2
RELEASE u1
RELEASE u1

FOO u1
REQUEST
REQUEST u1 extra
release u1
```

- [ ] **Step 4: Uruchom aplikację i zweryfikuj stdout**

Run: `./build/floorcontrol examples/commands.txt`
Expected (stdout):
```
GRANTED u1
DENIED u2
ILLEGAL u2
RELEASED u1
ILLEGAL u1
ILLEGAL u1
```
Oraz na stderr trzy komunikaty błędów: dla `FOO u1` (nieznane zdarzenie), `REQUEST` (brak uzytkownika), `REQUEST u1 extra` (nadmiarowe tokeny). Pusta linia jest pominięta bez wyjścia.

> Wyjaśnienie sekwencji: `REQUEST u1`→GRANTED; `REQUEST u2`→DENIED (zajęty); `RELEASE u2`→ILLEGAL (nie posiadacz); `RELEASE u1`→RELEASED (IDLE); `RELEASE u1`→ILLEGAL (w IDLE); pusta linia→pominięta; błędy parsowania→stderr; `release u1`→ILLEGAL (RELEASE w stanie IDLE; `release` to case-insensitive RELEASE, nie REQUEST).

- [ ] **Step 5: Zweryfikuj obsługę braku argumentu i błędnej ścieżki**

Run: `./build/floorcontrol; echo "exit=$?"`
Expected: stderr `Uzycie: ... <plik_polecen>`, `exit=1`.

Run: `./build/floorcontrol nieistniejacy.txt; echo "exit=$?"`
Expected: stderr `Nie mozna otworzyc pliku: nieistniejacy.txt`, `exit=1`.

- [ ] **Step 6: Uruchom pełny zestaw testów**

Run: `ctest --test-dir build --output-on-failure`
Expected: PASS — wszystkie testy (FloorControl + CommandParser) przechodzą.

- [ ] **Step 7: Commit**

```bash
git add app/main.cpp examples/commands.txt
git commit -m "Warstwa I/O: petla po pliku i wypisywanie wynikow"
```

---

## Weryfikacja końcowa

- [ ] `cmake -S . -B build && cmake --build build` — bez błędów i ostrzeżeń.
- [ ] `ctest --test-dir build --output-on-failure` — wszystkie testy zielone.
- [ ] `./build/floorcontrol examples/commands.txt` — wyjście zgodne z Task 4 Step 4.
- [ ] Logika `FloorControl` nie zawiera żadnego I/O (`grep -nE "iostream|fstream|cout|cerr" src/` nie zwraca nic).
- [ ] Parser i `main` są w `app/`, biblioteka zawiera wyłącznie `FloorControl`.
