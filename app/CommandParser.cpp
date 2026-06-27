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
}

}  // namespace fc
