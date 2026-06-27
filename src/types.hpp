#pragma once

namespace fc {

enum class State { IDLE, GRANTED };
enum class Event { REQUEST, RELEASE };
enum class TransitionResult { GRANTED, DENIED, RELEASED, ILLEGAL };

}  // namespace fc
