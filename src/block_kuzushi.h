#pragma once

#include <array>

namespace ctg {
// Provisional Game 1 geometry in the core's 320x240 pixel coordinates.
constexpr int block_field_left = 32, block_field_top = 16, block_field_width = 256, block_field_height = 240;
constexpr int block_cell = 2, block_columns = 14, block_rows = 6;
constexpr int block_brick_width = 7 * block_cell, block_brick_height = 3 * block_cell;
constexpr int block_brick_pitch = 9 * block_cell, block_row_pitch = 8;
constexpr int block_bank_left = block_field_left + (block_field_width - ((block_columns - 1) * block_brick_pitch + block_brick_width)) / 2;
constexpr int block_bank_top = block_field_top + 13 * block_cell;
constexpr int block_paddle_width = 12 * block_cell, block_paddle_height = 2 * block_cell;
constexpr int block_paddle_y = 218, block_ball_width = 3 * block_cell, block_ball_height = 2 * block_cell;

struct BlockKuzushiState {
    std::array<bool, block_columns * block_rows> bricks{};
    int paddle_x = block_field_left + (block_field_width - block_paddle_width) / 2,
            ball_x = block_field_left + (block_field_width - block_ball_width) / 2, ball_y = block_paddle_y - block_ball_height;
    int ball_vx = 1, ball_vy = -2;
    unsigned score = 0, previous_score = 0, balls_remaining = 3, banks_cleared = 0;
    bool serving = true, finished = false, cleared = false, rebuild_pending = false;
};

// Independent arcade approximation; no claim of original hardware behavior.
class BlockKuzushi {
public:
    BlockKuzushi() { reset(); }
    // Reset snapshots the current score; prepare starts a board without another snapshot.
    void reset(unsigned balls = 3);
    void prepare(unsigned balls = 3);
    // Direction is negative, zero or positive; serve is an edge-triggered action.
    void step(int direction, bool serve, bool infinite_lives = false);
    const BlockKuzushiState& state() const { return state_; }
private:
    bool hit_brick();
    BlockKuzushiState state_{};
    bool first_serve_pending_ = true, first_flight_ = false, passing_bank_ = false, infinite_wait_ = false;
    int first_flight_fraction_ = 0;
};
}
