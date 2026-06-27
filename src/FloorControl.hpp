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
