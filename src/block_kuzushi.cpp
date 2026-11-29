#include "block_kuzushi.h"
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
    first_flight_fraction_ = 0;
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

void BlockKuzushi::step(int direction, bool serve, bool infinite_lives) {
    if (state_.finished) return;
    state_.paddle_x = std::clamp(state_.paddle_x + ((direction > 0) - (direction < 0)) * 3,
                                 block_field_left, block_field_left + block_field_width - block_paddle_width);
    if (state_.serving) {
        if (first_serve_pending_) {
            state_.ball_x = state_.paddle_x + (block_paddle_width - block_ball_width) / 2;
            state_.ball_y = block_paddle_y - block_ball_height;
        }
        if (!infinite_lives && infinite_wait_ && state_.balls_remaining == 0) { state_.finished = true; return; }
        if (!serve || (!infinite_lives && state_.balls_remaining == 0)) return;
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
    // Move one pixel at a time to avoid tunneling through narrow bricks.
    const int horizontal = std::abs(state_.ball_vx);
    int vertical = std::abs(state_.ball_vy);
    if (first_flight_) {
        // Two horizontal pixels per frame and five vertical pixels per four frames.
        first_flight_fraction_ += 5;
        vertical = first_flight_fraction_ / 4;
        first_flight_fraction_ %= 4;
    }
    for (int i = 0; i < horizontal && !state_.finished; ++i) {
        const int dx = state_.ball_vx > 0 ? 1 : -1;
        state_.ball_x += dx;
        if (state_.ball_x < block_field_left || state_.ball_x + block_ball_width > block_field_left + block_field_width || (!passing_bank_ && hit_brick())) {
            state_.ball_x -= dx;
            state_.ball_vx = -state_.ball_vx;
        }
    }
    for (int i = 0; i < vertical && !state_.finished; ++i) {
        const int dy = state_.ball_vy > 0 ? 1 : -1;
        state_.ball_y += dy;
        if (passing_bank_ && state_.ball_y >= block_bank_top + (block_rows - 1) * block_row_pitch + block_brick_height)
            passing_bank_ = false;
        if (state_.ball_y < block_field_top || (!passing_bank_ && hit_brick())) {
            state_.ball_y -= dy;
            state_.ball_vy = -state_.ball_vy;
        } else if (dy > 0 && overlaps(state_.ball_x, state_.ball_y, block_ball_width, block_ball_height,
                                      state_.paddle_x, block_paddle_y, block_paddle_width, block_paddle_height)) {
            state_.ball_y -= dy;
            state_.ball_vy = -state_.ball_vy;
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
            const int offset = state_.ball_x + block_ball_width / 2 - (state_.paddle_x + block_paddle_width / 2);
            if (offset < -2) state_.ball_vx = -1;
            else if (offset > 2) state_.ball_vx = 1;
        } else if (state_.ball_y >= block_field_height) {
            passing_bank_ = false;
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
}
