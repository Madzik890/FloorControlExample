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
