#include "shooting.h"
#include "analog_motion.h"
#include "tennis_b.h"
#include <algorithm>
#include <limits>

namespace ctg {
void Shooting::clamp_shooter() {
    const int half_height = paddle_height(0) / 2;
    state_.shooter_y = std::clamp(state_.shooter_y, 24 - half_height, 216 + half_height);
}

void Shooting::set_options(bool high_speed, std::array<bool, 2> small_paddle) {
    high_speed_ = high_speed;
    small_paddle_ = small_paddle;
    clamp_shooter();
    target_position_ = std::clamp(target_position_, target_min_y() * 4, target_max_y() * 4 + 3);
    state_.target_y = target_position_ / 4;
}

unsigned Shooting::step(int direction, bool fire, int target_direction, bool automatic_target, bool human_shooter, std::array<int, 2> analog, int analog_sensitivity, int digital_sensitivity) {
    if (state_.finished) return sound_none;
    int shooter_movement;
    if (human_shooter && analog[0]) { digital_remainder_[0] = 0; shooter_movement = analog_motion(analog[0], 6, analog_remainder_[0], analog_sensitivity); }
    else { analog_remainder_[0] = 0; shooter_movement = human_shooter ? digital_motion(direction, 6, digital_sensitivity, digital_remainder_[0]) : std::clamp(direction, -1, 1) * 3; }
    state_.shooter_y += shooter_movement;
    clamp_shooter();
    const int half_height = paddle_height(0) / 2;
    if ((state_.shooter_y == 24 - half_height && analog[0] < 0) ||
        (state_.shooter_y == 216 + half_height && analog[0] > 0)) analog_remainder_[0] = 0;
    const int previous_target_position = target_position_;
    const int min_position = target_min_y() * 4;
    const int range = (target_max_y() - target_min_y() + 1) * 4;
    int movement;
    if (!automatic_target && analog[1]) { digital_remainder_[1] = 0; movement = analog_motion(analog[1], 24, analog_remainder_[1], analog_sensitivity); }
    else {
        analog_remainder_[1] = 0;
        movement = automatic_target ? static_cast<int>(target_speed_ % static_cast<unsigned>(range)) * target_direction_
                                    : digital_motion(target_direction, 24, digital_sensitivity, digital_remainder_[1]);
        if (automatic_target) digital_remainder_[1] = 0;
    }
    if (automatic_target && target_bounce_) {
        const int span = range - 1;
        const unsigned period = static_cast<unsigned>(span * 2);
        const int offset = target_position_ - min_position;
        const unsigned phase = static_cast<unsigned>(target_direction_ > 0 ? offset : 2 * span - offset);
        const unsigned next = (phase + target_speed_ % period) % period;
        target_position_ = min_position + (next <= static_cast<unsigned>(span) ? static_cast<int>(next) : static_cast<int>(period - next));
        if (target_speed_) target_direction_ = next < static_cast<unsigned>(span) ? 1 : -1;
    } else {
        target_position_ = (target_position_ - min_position + movement + range) % range + min_position;
    }
    state_.target_y = target_position_ / 4;
    state_.frame = state_.frame == std::numeric_limits<unsigned>::max() ? 0 : state_.frame + 1;
    // Half-frame units represent the target's 375 ms on / 125 ms off cycle.
    target_blink_phase_ = (target_blink_phase_ + 2) % 60;
    unsigned events = sound_none;
    if (fire && !state_.flying) {
        state_.flying = true;
        state_.hit = false;
        state_.shot_y = state_.shooter_y;
        shot_blink_phase_ = 0;
        shot_position_ = 190;
        state_.shot_x = shot_position_ / 4;
        events |= sound_shot | event_player1_shot;
    } else if (state_.flying) {
        // Half-frame units preserve the 19.5-frame (325 ms) cycle at 60 Hz.
        shot_blink_phase_ = (shot_blink_phase_ + 2) % 39;
    }
    if (state_.flying) {
        shot_position_ += high_speed_ ? 24 : 12;
        state_.shot_x = shot_position_ / 4;
        bool target_overlap = state_.shot_y + 2 > target_top() && state_.shot_y - 2 < target_top() + paddle_height(1);
        if (!automatic_target && (analog[1] ? analog_sensitivity : digital_sensitivity) > 100) {
            const int direction_step = (movement > 0) - (movement < 0);
            for (int offset = 0; offset != movement && !target_overlap; offset += direction_step) {
                const int position = (previous_target_position - min_position + offset + range) % range + min_position;
                const int top = position / 4 + (33 - paddle_height(1)) / 2;
                target_overlap = state_.shot_y + 2 > top && state_.shot_y - 2 < top + paddle_height(1);
            }
        }
        if (!state_.hit && state_.shot_x + 7 > 265 && state_.shot_x < 273 && target_overlap) {
            state_.hit = true;
            if (state_.hits < std::numeric_limits<unsigned>::max()) ++state_.hits;
            events |= sound_paddle;
        }
        if (state_.shot_x >= 320) {
            state_.flying = false;
            state_.hit = false;
            events |= sound_point;
            if (state_.shots < std::numeric_limits<unsigned>::max()) ++state_.shots;
            if (!endless_ && state_.shots >= shot_limit_) { state_.finished = true; events |= sound_win; }
        }
    }
    return events;
}
}
