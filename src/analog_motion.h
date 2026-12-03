#pragma once
#include <algorithm>
#include <cstdlib>

namespace ctg {
// Signed fixed-point remainder is discarded on stop or reversal.
inline int analog_motion(int axis, int speed, int& remainder, int sensitivity = 100) {
    constexpr int deadzone = 8192, range = 32767 - deadzone;
    axis = std::clamp(axis, -32767, 32767);
    if (std::abs(axis) <= deadzone) { remainder = 0; return 0; }
    const int deflection = axis > 0 ? axis - deadzone : axis + deadzone;
    if ((remainder > 0 && deflection < 0) || (remainder < 0 && deflection > 0)) remainder = 0;
    remainder += deflection * speed * sensitivity;
    const int movement = remainder / (range * 100);
    remainder %= range * 100;
    return movement;
}

inline int digital_motion(int direction, int speed, int sensitivity, int& remainder) {
    direction = (direction > 0) - (direction < 0);
    if (!direction || (remainder > 0 && direction < 0) || (remainder < 0 && direction > 0)) remainder = 0;
    remainder += direction * speed * sensitivity;
    const int movement = remainder / 100;
    remainder %= 100;
    return movement;
}
}
