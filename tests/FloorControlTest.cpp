#include <gtest/gtest.h>

#include "FloorControl.hpp"

using fc::FloorControl;
using fc::State;
using fc::Event;
using fc::TransitionResult;

TEST(FloorControl, StanPoczatkowyToIdle) {
    FloorControl floor;
    EXPECT_EQ(floor.state(), State::IDLE);
    EXPECT_TRUE(floor.holder().empty());
}

TEST(FloorControl, IdleRequestNadajeFloor) {
    FloorControl floor;

    const auto result = floor.handle(Event::REQUEST, "u1");

    EXPECT_EQ(result, TransitionResult::GRANTED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}

TEST(FloorControl, IdleReleaseJestNielegalne) {
    FloorControl floor;

    const auto result = floor.handle(Event::RELEASE, "u1");

    EXPECT_EQ(result, TransitionResult::ILLEGAL);
    EXPECT_EQ(floor.state(), State::IDLE);
    EXPECT_TRUE(floor.holder().empty());
}

TEST(FloorControl, GrantedRequestJestOdrzucane) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");  // przejście do GRANTED

    const auto result = floor.handle(Event::REQUEST, "u2");

    EXPECT_EQ(result, TransitionResult::DENIED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}

TEST(FloorControl, GrantedRequestOdPosiadaczaJestOdrzucane) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");  // przejście do GRANTED

    const auto result = floor.handle(Event::REQUEST, "u1");  // posiadacz prosi ponownie

    EXPECT_EQ(result, TransitionResult::DENIED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}

TEST(FloorControl, GrantedReleasePrzezPosiadaczaZwalniaFloor) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");

    const auto result = floor.handle(Event::RELEASE, "u1");

    EXPECT_EQ(result, TransitionResult::RELEASED);
    EXPECT_EQ(floor.state(), State::IDLE);
    EXPECT_TRUE(floor.holder().empty());
}

TEST(FloorControl, GrantedReleasePrzezNiePosiadaczaJestNielegalne) {
    FloorControl floor;
    floor.handle(Event::REQUEST, "u1");

    const auto result = floor.handle(Event::RELEASE, "u2");

    EXPECT_EQ(result, TransitionResult::ILLEGAL);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u1");
}

TEST(FloorControl, SekwencjaRequestReleaseRequest) {
    FloorControl floor;

    EXPECT_EQ(floor.handle(Event::REQUEST, "u1"), TransitionResult::GRANTED);
    EXPECT_EQ(floor.handle(Event::RELEASE, "u1"), TransitionResult::RELEASED);
    EXPECT_EQ(floor.state(), State::IDLE);

    EXPECT_EQ(floor.handle(Event::REQUEST, "u2"), TransitionResult::GRANTED);
    EXPECT_EQ(floor.state(), State::GRANTED);
    EXPECT_EQ(floor.holder(), "u2");
}
