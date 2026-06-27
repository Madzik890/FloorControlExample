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
