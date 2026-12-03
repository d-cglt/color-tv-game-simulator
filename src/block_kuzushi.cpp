#include "block_kuzushi.h"
#include "analog_motion.h"
#include <algorithm>
#include <cstdlib>

namespace ctg {
namespace {
bool overlaps(int x, int y, int w, int h, int bx, int by, int bw, int bh) {
    return x < bx + bw && x + w > bx && y < by + bh && y + h > by;
}
}

void BlockKuzushi::reset(unsigned balls) {
    state_.previous_score = state_.score;
    prepare(balls);
}

void BlockKuzushi::prepare(unsigned balls) {
    const unsigned previous_score = state_.previous_score;
    state_ = {};
    state_.previous_score = previous_score;
    state_.bricks.fill(true);
    state_.balls_remaining = balls == 5 || balls == 7 ? balls : 3;
    first_serve_pending_ = true;
    first_flight_ = passing_bank_ = infinite_wait_ = false;
    feint_active_ = feint_eligible_ = false;
    speed_level_ = speed_x_fraction_ = speed_y_fraction_ = 0;
    feint_x_fraction_ = feint_y_fraction_ = 0;
    first_flight_fraction_ = 0;
    reset_input();
}

bool BlockKuzushi::hit_brick() {
    for (int row = 0; row < block_rows; ++row) {
        for (int col = 0; col < block_columns; ++col) {
            auto& brick = state_.bricks[row * block_columns + col];
            if (brick && overlaps(state_.ball_x, state_.ball_y, block_ball_width, block_ball_height,
                                  block_bank_left + col * block_brick_pitch, block_bank_top + row * block_row_pitch,
                                  block_brick_width, block_brick_height)) {
                brick = false;
                state_.score += row < 2 ? 8 : row < 4 ? 4 : 2;
                speed_level_ = std::max(speed_level_, static_cast<int>(block_brick_color(row)));
                if (std::none_of(state_.bricks.begin(), state_.bricks.end(), [](bool present) { return present; })) {
                    ++state_.banks_cleared;
                    state_.rebuild_pending = state_.banks_cleared == 1;
                    state_.cleared = state_.banks_cleared == 2;
                }
                return true;
            }
        }
    }
    return false;
}

bool BlockKuzushi::step(int direction, bool serve, bool infinite_lives, int analog, int analog_sensitivity, int digital_sensitivity) {
    if (state_.finished) return false;

    bool paddle_hit = false;
    const int previous_paddle_x = state_.paddle_x;
    const int paddle_width = state_.paddle_width;
    const int paddle_min_x = block_field_left + paddle_width / 8 - paddle_width;
    const int paddle_max_x = block_field_left + block_field_width - paddle_width / 8;
    int movement;
    if (analog) { digital_remainder_ = 0; movement = analog_motion(analog, 3, analog_remainder_, analog_sensitivity); }
    else { analog_remainder_ = 0; movement = digital_motion(direction, 3, digital_sensitivity, digital_remainder_); }
    state_.paddle_x = std::clamp(state_.paddle_x + movement, paddle_min_x, paddle_max_x);
    if ((state_.paddle_x == paddle_min_x && analog < 0) ||
        (state_.paddle_x == paddle_max_x && analog > 0)) reset_input();
    if (state_.serving) {
        if (first_serve_pending_) {
            state_.ball_x = state_.paddle_x + (paddle_width - block_ball_width) / 2;
            state_.ball_y = block_paddle_y - block_ball_height;
        }
        if (!infinite_lives && infinite_wait_ && state_.balls_remaining == 0) { state_.finished = true; return false; }
        if (!serve || (!infinite_lives && state_.balls_remaining == 0)) return false;
        if (!infinite_lives) --state_.balls_remaining;
        infinite_wait_ = false;
        state_.serving = false;
        if (first_serve_pending_) {
            first_serve_pending_ = false;
            first_flight_ = passing_bank_ = true;
            state_.ball_x = block_field_left + block_field_width - block_ball_width;
            state_.ball_y = block_field_top + block_cell;
            state_.ball_vx = -2;
            state_.ball_vy = 1;
        } else {
            passing_bank_ = true;
        }
    }

    if (!state_.serving && serve && feint_eligible_) {
        feint_active_ = true;
        feint_eligible_ = false;
        feint_x_fraction_ = feint_y_fraction_ = 0;
    }

    // Move one pixel at a time to avoid tunneling through narrow bricks.
    int horizontal = std::abs(state_.ball_vx);
    int vertical = std::abs(state_.ball_vy);
    if (first_flight_) {
        // Two horizontal pixels per frame and five vertical pixels per four frames.
        first_flight_fraction_ += 5;
        vertical = first_flight_fraction_ / 4;
        first_flight_fraction_ %= 4;
    }
    speed_x_fraction_ += horizontal * (2 + speed_level_);
    speed_y_fraction_ += vertical * (2 + speed_level_);
    horizontal = speed_x_fraction_ / 2;
    vertical = speed_y_fraction_ / 2;
    speed_x_fraction_ %= 2;
    speed_y_fraction_ %= 2;
    if (feint_active_) {
        // A modest slowdown with a flatter trajectory, without changing rebound velocity.
        feint_x_fraction_ += horizontal * 3;
        feint_y_fraction_ += vertical;
        horizontal = feint_x_fraction_ / 4;
        vertical = feint_y_fraction_ / 2;
        feint_x_fraction_ %= 4;
        feint_y_fraction_ %= 2;
    }
    // Distribute each axis over the frame instead of tracing an L-shaped path.
    const int steps = std::max(horizontal, vertical);
    int x_progress = steps - 1, y_progress = steps - 1;
    for (int i = 0; i < steps && !state_.finished; ++i) {
        x_progress += horizontal;
        y_progress += vertical;
        if (x_progress >= steps) {
            x_progress -= steps;
            const int dx = state_.ball_vx > 0 ? 1 : -1;
            state_.ball_x += dx;
            if (state_.ball_x < block_field_left || state_.ball_x + block_ball_width > block_field_left + block_field_width || (!passing_bank_ && hit_brick())) {
                state_.ball_x -= dx;
                state_.ball_vx = -state_.ball_vx;
            }
        }
        if (y_progress >= steps) {
            y_progress -= steps;
            const int dy = state_.ball_vy > 0 ? 1 : -1;
            state_.ball_y += dy;
            if (passing_bank_ && state_.ball_y >= block_bank_top + (block_rows - 1) * block_row_pitch + block_brick_height)
                passing_bank_ = false;
            const bool hit_ceiling = state_.ball_y < block_field_top;
            if (hit_ceiling || (!passing_bank_ && hit_brick())) {
                if (hit_ceiling && state_.paddle_width == block_paddle_width) {
                    state_.paddle_width = block_paddle_width / 2;
                    state_.paddle_x += (block_paddle_width - state_.paddle_width) / 2;
                    state_.paddle_x = std::clamp(state_.paddle_x,
                        block_field_left + state_.paddle_width / 8 - state_.paddle_width,
                        block_field_left + block_field_width - state_.paddle_width / 8);
                }
                state_.ball_y -= dy;
                state_.ball_vy = -state_.ball_vy;
            } else if (dy > 0 && overlaps(state_.ball_x, state_.ball_y, block_ball_width, block_ball_height,
                                          (analog ? analog_sensitivity : digital_sensitivity) > 100 ? std::min(previous_paddle_x, state_.paddle_x) : state_.paddle_x,
                                          block_paddle_y, paddle_width + ((analog ? analog_sensitivity : digital_sensitivity) > 100 ? std::abs(state_.paddle_x - previous_paddle_x) : 0), block_paddle_height)) {
                state_.ball_y -= dy;
                state_.ball_vy = -state_.ball_vy;
                paddle_hit = true;
                if (first_flight_) {
                    first_flight_ = passing_bank_ = false;
                    state_.ball_vx = state_.ball_vx < 0 ? -1 : 1;
                    state_.ball_vy = -2;
                }
                // Only the first cleared bank is rebuilt, on a subsequent paddle return.
                if (state_.rebuild_pending) {
                    state_.bricks.fill(true);
                    state_.rebuild_pending = false;
                }
                const int offset = state_.ball_x + block_ball_width / 2 - (state_.paddle_x + paddle_width / 2);
                // The large paddle's center third is provisional; any small-paddle hit allows a feint.
                feint_active_ = false;
                feint_eligible_ = paddle_width < block_paddle_width || (offset >= -paddle_width / 6 && offset < paddle_width / 6);
                feint_x_fraction_ = feint_y_fraction_ = 0;
                // The manual's contact diagrams send each half away from the paddle center.
                state_.ball_vx = offset < 0 ? -1 : 1;
            } else if (state_.ball_y >= block_field_height) {
                passing_bank_ = false;
                feint_active_ = feint_eligible_ = false;
                speed_level_ = speed_x_fraction_ = speed_y_fraction_ = 0;
                if (state_.balls_remaining == 0 && !infinite_lives) state_.finished = true;
                else {
                    state_.serving = true;
                    infinite_wait_ = infinite_lives && state_.balls_remaining == 0;
                    state_.ball_x = std::clamp(state_.ball_x, block_field_left,
                                               block_field_left + block_field_width - block_ball_width);
                    state_.ball_y = block_field_top + block_cell;
                }
                break;
            }
        }
    }
    return paddle_hit;
}
}
