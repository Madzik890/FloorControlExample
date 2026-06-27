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
