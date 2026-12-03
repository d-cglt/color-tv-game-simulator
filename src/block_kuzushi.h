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
enum class BlockBrickColor { green, orange, red };
constexpr BlockBrickColor block_brick_color(int row) {
    return row < 2 ? BlockBrickColor::red : row < 4 ? BlockBrickColor::orange : BlockBrickColor::green;
}
constexpr int block_paddle_width = 12 * block_cell, block_paddle_height = 2 * block_cell;
// Match the rally games' minimum one-eighth paddle overlap with the field.
constexpr int block_paddle_visible_min = block_paddle_width / 8;
constexpr int block_paddle_min_x = block_field_left + block_paddle_visible_min - block_paddle_width;
constexpr int block_paddle_max_x = block_field_left + block_field_width - block_paddle_visible_min;
constexpr int block_paddle_y = 218, block_ball_width = 3 * block_cell, block_ball_height = 2 * block_cell;

struct BlockKuzushiState {
    std::array<bool, block_columns * block_rows> bricks{};
    int paddle_x = block_field_left + (block_field_width - block_paddle_width) / 2,
            ball_x = block_field_left + (block_field_width - block_ball_width) / 2, ball_y = block_paddle_y - block_ball_height;
    int paddle_width = block_paddle_width;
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
    // Serve is edge-triggered. Returns true on a paddle hit.
    bool step(int direction, bool serve, bool infinite_lives = false, int analog = 0, int analog_sensitivity = 100, int digital_sensitivity = 100);
    void reset_input() { analog_remainder_ = digital_remainder_ = 0; }
    const BlockKuzushiState& state() const { return state_; }
private:
    bool hit_brick();

    BlockKuzushiState state_{};
    bool first_serve_pending_ = true, first_flight_ = false, passing_bank_ = false, infinite_wait_ = false;
    bool feint_active_ = false, feint_eligible_ = false;
    int speed_level_ = 0, speed_x_fraction_ = 0, speed_y_fraction_ = 0;
    int feint_x_fraction_ = 0, feint_y_fraction_ = 0;
    int first_flight_fraction_ = 0, analog_remainder_ = 0, digital_remainder_ = 0;
};
}
