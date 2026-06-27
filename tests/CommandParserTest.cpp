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
