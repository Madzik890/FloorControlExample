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

## Dokumentacja

- Specyfikacja: `docs/superpowers/specs/2026-06-27-floorcontrol-symulator-design.md`
- Plan implementacyjny (TDD, krok po kroku): `docs/superpowers/plans/2026-06-27-floorcontrol-symulator.md`
