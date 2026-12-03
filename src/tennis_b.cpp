#include "tennis_b.h"
#include "analog_motion.h"
#include "hockey_ball.h"
#include "tennis_a_blocks.h"
#include <algorithm>
#include <limits>
#include <cstdlib>
#include <cmath>

namespace ctg {
TennisB::TennisB(bool doubles, bool hockey, bool volleyball, bool tennis_a, bool hockey_a, bool volleyball_a, bool ping_pong) { state_.ping_pong = ping_pong; state_.doubles = doubles; state_.hockey = hockey; state_.volleyball = volleyball; state_.tennis_a = tennis_a; state_.hockey_a = hockey_a; state_.volleyball_a = volleyball_a; reset(); }


// Independent deterministic approximation, not the reference's random sequence.
void TennisB::hockey_serve() {

    const auto next_random = [this]() {
        random_state_ = random_state_ * 1664525u + 1013904223u;
        return random_state_ >> 8;
    };
    // hockey_x maps these centers to 64 and 256: the seven-pixel ball
    // starts at display x=61 (grid X04) or x=253 (grid X36).
    state_.ball_x = serving_side_ == 0 ? 35 : 286;
    state_.ball_y = state_.paddle_y[serving_side_];
    if (previous_trajectory_) {
        state_.ball_vx = (serving_side_ == 0 ? 1 : -1) * (serve_vx_ ? std::abs(serve_vx_) : 4 * (state_.high_speed ? 2 : 1));
        state_.ball_vy = serve_vy_;
        return;
    }
    // Consume the original position draw to retain the initial angle sequence.
    next_random();
    state_.ball_vx = (serving_side_ == 0 ? 4 : -4) * (state_.high_speed ? 2 : 1);
    const bool downward = (next_random() % 2u) != 0;
    const int max_slope = downward && serving_side_ == 1 ? 6 : 4;
    // A horizontal integer trajectory outside the opening would never score.
    const int magnitude = 1 + static_cast<int>(next_random() % max_slope);
    state_.ball_vy = magnitude * (state_.high_speed ? 2 : 1);
}

int TennisB::paddle_rebound(int owner, int offset) {
    const int speed = state_.high_speed ? 2 : 1;
    int rebound;
    if (movement_rebound_ && paddle_displacement_[owner] != 0) {
        const int distance = std::abs(offset);
        const int magnitude = distance <= 3 ? 0 : distance <= 7 ? 1 : distance <= 14 ? 2 : 3;
        rebound = (paddle_displacement_[owner] < 0 ? -magnitude : magnitude) * speed;
    } else {
        rebound = (offset < -7 ? -3 : offset > 7 ? 3 : (state_.ball_vy < 0 ? -2 : 2)) * speed;
    }
    if (!anti_stalemate_ || rebound != 0) {
        horizontal_rebounds_ = 0;
    } else if (++horizontal_rebounds_ == 3) {
        horizontal_rebounds_ = 0;
        rebound = speed;
    }
    return rebound;
}

void TennisB::reset() {
    const bool doubles = state_.doubles, hockey = state_.hockey, volleyball = state_.volleyball, tennis_a = state_.tennis_a, hockey_a = state_.hockey_a, volleyball_a = state_.volleyball_a, ping_pong = state_.ping_pong;
    const bool high_speed = state_.high_speed, ice_hockey = state_.ice_hockey;
    const auto small_paddle = state_.small_paddle;
    state_ = {};
    paddle_displacement_ = {};
    analog_remainder_ = {};
    digital_remainder_ = {};
    ice_velocity_ = {};
    ice_remainder_ = {};
    state_.ice_hockey = ice_hockey;
    paddle_missed_ = {};
    horizontal_rebounds_ = 0;
    state_.high_speed = high_speed;
    state_.small_paddle = small_paddle;
    state_.doubles = doubles;
    state_.hockey = hockey;
    state_.volleyball = volleyball;
    state_.volleyball_a = volleyball_a;
    state_.tennis_a = tennis_a;
    state_.hockey_a = hockey_a;
    state_.ping_pong = ping_pong;
    last_block_ = -1;
    block_collision_speed_ = 0;
    volleyball_block_bounces_ = 0;
    state_.winner = -1;
    state_.paddle_y = {height / 2, height / 2};
    random_state_ = 1;
    serving_side_ = 0;
    serve_vx_ = serve_vy_ = 0;
    previous_trajectory_ = false;
    hockey_scoring_side_ = false;
    tennis_spawning_ = false;
    state_.serve_wait = hockey_serve_delay;
}

int TennisB::paddle_min_for_size(bool small) {
    const int min_center = field_top + paddle_visible_min - (small ? 8 : 16);
    int y = -height;
    while (hockey_y(y) < min_center) ++y;
    return y;
}

int TennisB::paddle_max_for_size(bool small) {
    const int max_center = field_bottom - paddle_visible_min + (small ? 8 : 16);
    int y = 2 * height;
    while (hockey_y(y) > max_center) --y;
    return y;
}

int TennisB::paddle_top(int owner) const {
    return hockey_y(state_.paddle_y[owner]) - paddle_pixels(owner) / 2;
}

int TennisB::paddle_visible_top(int owner) const {
    return std::max(field_top, paddle_top(owner));
}

int TennisB::paddle_visible_bottom(int owner) const {
    return std::min(field_bottom, paddle_top(owner) + paddle_pixels(owner));
}

unsigned TennisB::step(TennisInput input) {
    if (state_.winner != -1) return sound_none;
    const int controls[] = {input.left, input.right};
    const auto previous_paddles = state_.paddle_y;
    for (int i = 0; i < 2; ++i) {
        const int direction = (controls[i] > 0) - (controls[i] < 0);
        const int previous_y = state_.paddle_y[i];
        int movement;
        if (state_.ice_hockey) {
            int target = direction * paddle_speed * (input.human[i] ? 2 : 1) * 256;
            if (input.human[i] && input.analog[i]) {
                const int axis = std::clamp(input.analog[i], -32767, 32767);
                const int magnitude = std::max(0, std::abs(axis) - 8192);
                target = (axis < 0 ? -1 : 1) * magnitude * (paddle_speed * 2 * 256) / (32767 - 8192);
            }
            if (input.human[i]) target = target * (input.analog[i] ? input.analog_sensitivity : input.digital_sensitivity) / 100;
            ice_velocity_[i] += (target - ice_velocity_[i]) / (target ? 4 : 8);
            if (!target && std::abs(ice_velocity_[i]) < 4) ice_velocity_[i] = 0;
            ice_remainder_[i] += ice_velocity_[i];
            movement = ice_remainder_[i] / 256;
            ice_remainder_[i] %= 256;
        } else if (input.human[i] && input.analog[i]) {
            digital_remainder_[i] = 0;
            movement = analog_motion(input.analog[i], paddle_speed * 2, analog_remainder_[i], input.analog_sensitivity);
        } else {
            analog_remainder_[i] = 0;
            movement = input.human[i] ? digital_motion(direction, paddle_speed * 2, input.digital_sensitivity, digital_remainder_[i])
                                      : direction * paddle_speed;
        }
        state_.paddle_y[i] = std::clamp(state_.paddle_y[i] + movement, paddle_min(i), paddle_max(i));
        if ((state_.paddle_y[i] == paddle_min(i) && input.analog[i] < 0) ||
            (state_.paddle_y[i] == paddle_max(i) && input.analog[i] > 0)) analog_remainder_[i] = 0;
        if (state_.ice_hockey && ((state_.paddle_y[i] == paddle_min(i) && ice_velocity_[i] < 0) ||
                                  (state_.paddle_y[i] == paddle_max(i) && ice_velocity_[i] > 0)))
            ice_velocity_[i] = ice_remainder_[i] = 0;
        const int displacement = state_.paddle_y[i] - previous_y;
        if (displacement != 0) paddle_displacement_[i] = displacement;
    }

    const auto needs_sweep = [&](int owner) {
        const int sensitivity = input.analog[owner] ? input.analog_sensitivity : input.digital_sensitivity;
        // Ice can retain high-speed momentum after the controlling input is released or changed.
        const bool fast_ice = state_.ice_hockey &&
            (std::abs(state_.paddle_y[owner] - previous_paddles[owner]) > paddle_speed * 2 ||
             std::abs(ice_velocity_[owner]) > paddle_speed * 2 * 256);
        return input.human[owner] && (sensitivity > 100 || fast_ice);
    };
    const auto swept_top = [&](int owner) {
        const int top = paddle_visible_top(owner);
        return needs_sweep(owner) ? std::max(field_top, std::min(top, hockey_y(previous_paddles[owner]) - paddle_pixels(owner) / 2)) : top;
    };
    const auto swept_bottom = [&](int owner) {
        const int bottom = paddle_visible_bottom(owner);
        return needs_sweep(owner) ? std::min(field_bottom, std::max(bottom, hockey_y(previous_paddles[owner]) + paddle_pixels(owner) / 2)) : bottom;
    };

    if (state_.serve_wait) {
        horizontal_rebounds_ = 0;
        if (--state_.serve_wait == 0) {
            hockey_serve();
            tennis_spawning_ = !state_.hockey && !state_.volleyball;

        }
        return sound_none;
    }

    unsigned sounds = sound_none;
    const auto obstacle_vy = [this](int vy) {
        if (vy != state_.ball_vy) horizontal_rebounds_ = 0;
        state_.ball_vy = vy;
    };
    const auto score = [this, &sounds](int scorer) {
        horizontal_rebounds_ = 0;
        paddle_missed_ = {};
        if (state_.score[scorer] < std::numeric_limits<unsigned>::max()) ++state_.score[scorer];
        volleyball_block_bounces_ = 0;
        hockey_scoring_side_ = false;
        sounds |= sound_point;
        if (!endless_ && state_.score[scorer] >= winning_score_) {
            state_.winner = scorer;
            state_.ball_vx = state_.ball_vy = 0;
            sounds |= sound_win;
        } else {
            serving_side_ = scorer;
            serve_vx_ = state_.ball_vx;
            serve_vy_ = state_.ball_vy;
            previous_trajectory_ = true;
            state_.ball_vx = state_.ball_vy = 0;
            state_.serve_wait = hockey_serve_delay;
            tennis_spawning_ = false;
        }
    };
    // Hockey can also escape vertically after entering the scoring side.
    const std::int64_t display_y = 21 + static_cast<std::int64_t>(state_.ball_y) * 188 / 240;
    if (state_.hockey && (display_y + 3 <= 0 || display_y - 2 >= height)) {
        score(0);
        return sounds;
    }
    if (tennis_spawning_ && hockey_x(state_.ball_x) >= 75 && hockey_x(state_.ball_x) <= 200)
        tennis_spawning_ = false;
    const int old_x = state_.ball_x;
    if (state_.hockey && (hockey_x(old_x) - 3 <= 35 || hockey_x(old_x) + 3 >= 285))
        hockey_scoring_side_ = true;
    // The reference tests the pre-movement center in its 1280-pixel display.
    // Compare against the same quantized center used by our 320-pixel renderer.
    if (state_.volleyball && !state_.volleyball_a && 635 <= 4 * hockey_x(old_x) && 4 * hockey_x(old_x) <= 645) {
        random_state_ = random_state_ * 1664525u + 1013904223u;
        if ((random_state_ >> 8) % 10u != 0) obstacle_vy(-state_.ball_vy);
        sounds |= sound_wall;
    }
    if (state_.tennis_a) {
        for (int color = 0; color < 2; ++color) {
            for (int row = 0; row < 6; ++row) {
                for (int col = 0; col < tennis_a_block_columns; ++col) {
                    const auto block = tennis_a_block(color, row, col);
                    const int x = hockey_x(state_.ball_x), y = hockey_y(state_.ball_y);
                    if (x + 4 <= block.x || x - 3 >= block.x + block.width ||
                        y + 3 <= block.y || y - 2 >= block.y + block.height) continue;
                    const int id = (color * 6 + row) * tennis_a_block_columns + col;
                    if (last_block_ != id || block_collision_speed_ != state_.ball_vy) {
                        sounds |= sound_wall;
                        last_block_ = id;
                        block_collision_speed_ = state_.ball_vy;
                    }
                    if ((block.red && state_.ball_vy > 0) || (!block.red && state_.ball_vy < 0)) {
                        obstacle_vy(-state_.ball_vy);
                        // Place the rendered ball immediately outside the struck face.
                        if (block.red) {
                            while (hockey_y(state_.ball_y) + 3 > block.y) --state_.ball_y;
                        } else {
                            while (hockey_y(state_.ball_y) - 2 < block.y + block.height) ++state_.ball_y;
                        }
                    }
                }
            }
        }
    }
    if (state_.volleyball_a && state_.ball_vx != 0) {
        // Resolve the first crossed block face in travel order; the integer court
        // step can otherwise skip a thin block or reflect repeatedly inside it.
        int hit_face = state_.ball_vx > 0 ? width + 1 : -1;
        bool hit = false;
        TennisABlock hit_block{};
        for (int color = 0; color < 2; ++color)
            for (int row = 0; row < 6; ++row)
                for (int col = 0; col < tennis_a_block_columns; ++col) {
                    const auto block = tennis_a_block(color, row, col);
                    if (block.red != (state_.ball_vx < 0)) continue;
                    const int y = hockey_y(state_.ball_y);
                    if (y + 3 <= block.y || y - 2 >= block.y + block.height) continue;
                    int face = 0;
                    if (state_.ball_vx > 0) {
                        while (hockey_x(face) + 4 <= block.x) ++face;
                        if (state_.ball_x <= face && state_.ball_x + state_.ball_vx >= face && face < hit_face) {
                            hit_face = face; hit = true; hit_block = block;
                        }
                    } else {
                        face = width;
                        while (hockey_x(face) - 3 >= block.x + block.width) --face;
                        if (state_.ball_x >= face && state_.ball_x + state_.ball_vx <= face && face > hit_face) {
                            hit_face = face; hit = true; hit_block = block;
                        }
                    }
                }
        if (hit) {
            state_.ball_x = 2 * hit_face - state_.ball_x;
            const bool directed = volleyball_block_bounces_ < 10;
            if (directed) {
                // Normalize contact by the reference's nominal 130-pixel paddle height.
                const double offset = std::clamp((4.0 * hockey_y(state_.ball_y) - (4.0 * hit_block.y + 12.5)) / 65.0, -1.0, 1.0);
                obstacle_vy(static_cast<int>(std::lround(std::abs(state_.ball_vx) * std::tan(offset * 50.0 * 3.14159265358979323846 / 180.0))));
            } else {
                random_state_ = random_state_ * 1664525u + 1013904223u;
                const unsigned choice = random_state_ >> 8;
                if (state_.ball_vy == 0) obstacle_vy((static_cast<int>(choice % 3u) - 1) * std::abs(state_.ball_vx));
                else if (choice % 2u == 0) obstacle_vy(-state_.ball_vy);
                else obstacle_vy(0);
            }
            ++volleyball_block_bounces_;
            state_.ball_vx = -state_.ball_vx;
            sounds |= sound_paddle;
        }
    }
    if (state_.ping_pong && state_.ball_vx != 0) {
        // The visible net is dashed, but its lower collision region is solid.
        int left_face = 0, right_face = width;
        while (hockey_x(left_face) + 3 < 156) ++left_face;
        while (hockey_x(right_face) - 3 >= 164) --right_face;
        const bool crosses = state_.ball_vx > 0 ? old_x < left_face && old_x + state_.ball_vx >= left_face
                                                : old_x > right_face && old_x + state_.ball_vx <= right_face;
        if (crosses && hockey_y(state_.ball_y) + 3 >= 155) {
            const int face = state_.ball_vx > 0 ? left_face : right_face;
            state_.ball_x = 2 * face - state_.ball_x;
            state_.ball_vx = -state_.ball_vx;
            sounds |= sound_wall;
        } else if (hockey_y(state_.ball_y) + 3 < 155 &&
                   ((hockey_x(old_x) <= 160 && hockey_x(old_x + state_.ball_vx) >= 160) ||
                    (hockey_x(old_x) >= 160 && hockey_x(old_x + state_.ball_vx) <= 160))) {
            if (state_.ball_vy < 0) obstacle_vy(-state_.ball_vy);
            sounds |= sound_wall;
        }
    }
    state_.ball_x += state_.ball_vx;
    state_.ball_y += state_.ball_vy;
    if (!hockey_scoring_side_ && ((state_.ball_y < ball_radius && state_.ball_vy < 0) ||
                                  (state_.ball_y > height - ball_radius && state_.ball_vy > 0))) {
        if (state_.ball_y < ball_radius) state_.ball_y = 2 * ball_radius - state_.ball_y;
        else state_.ball_y = 2 * (height - ball_radius) - state_.ball_y;
        obstacle_vy(-state_.ball_vy);
        sounds |= sound_wall;
    }


    if (state_.hockey_a) {
        // Collision region is continuous despite the dashed visual treatment.
        int left_face = 0, right_face = width;
        while (hockey_x(left_face) + 3 < 156) ++left_face;
        while (hockey_x(right_face) - 3 >= 164) --right_face;
        const bool crosses = state_.ball_vx > 0 ? old_x < left_face && state_.ball_x >= left_face
                                                : state_.ball_vx < 0 && old_x > right_face && state_.ball_x <= right_face;
        const int y = hockey_y(state_.ball_y);
        if (crosses && (state_.hockey_barrier_closed || y - 2 <= 68 || y + 3 >= 155)) {
            const int face = state_.ball_vx > 0 ? left_face : right_face;
            state_.ball_x = 2 * face - state_.ball_x;
            state_.ball_vx = -state_.ball_vx;
            state_.hockey_barrier_closed = false;
            sounds |= sound_wall;
        }
    }

    if (state_.doubles && state_.hockey) {
        for (int i = 0; i < 2; ++i) {
            const int paddle_x = i == 0 ? hockey_inner_left : hockey_inner_right;
            const int owner = 1 - i;
            const int face = hockey_paddle_face(paddle_x, state_.ball_vx > 0);
            const bool crosses = state_.ball_vx > 0 ? old_x < face && state_.ball_x >= face
                                                    : state_.ball_vx < 0 && old_x > face && state_.ball_x <= face;
            const int top = swept_top(owner);
            const int bottom = swept_bottom(owner);
            const int ball_y = hockey_y(state_.ball_y);
            if (crosses && ball_y + 3 > top && ball_y - 2 < bottom) {
                // The swapped inner paddles face the opposing goal; their backs face center.
                const bool back = i == 0 ? state_.ball_vx < 0 : state_.ball_vx > 0;
                if (back) {
                    state_.ball_vy = -state_.ball_vy;
                } else {
                    const int offset = state_.ball_y - state_.paddle_y[owner];
                    state_.ball_x = 2 * face - state_.ball_x;
                    state_.ball_vx = -state_.ball_vx;
                    state_.ball_vy = paddle_rebound(owner, offset);
                }
                sounds |= sound_paddle | (owner == 0 ? event_player1_hit : event_player2_hit);
                break;
            }
        }
    } else if (state_.doubles && !tennis_spawning_) {
        // Tennis inner paddles allow behind-side crossings without deflection.
        for (int i = 0; i < 2; ++i) {
            const int x = i == 0 ? inner_left : inner_right;
            const int face = x + (state_.ball_vx < 0 ? ball_radius : -ball_radius);
            const bool crosses = i == 0 ? state_.ball_vx < 0 && old_x >= face && state_.ball_x <= face
                                        : state_.ball_vx > 0 && old_x <= face && state_.ball_x >= face;
            const int offset = state_.ball_y - state_.paddle_y[i];
            const bool overlaps = hockey_y(state_.ball_y) + 3 > swept_top(i) && hockey_y(state_.ball_y) - 2 < swept_bottom(i);
            if (crosses && overlaps) {
                state_.ball_x = 2 * face - state_.ball_x;
                state_.ball_vx = -state_.ball_vx;
                state_.ball_vy = paddle_rebound(i, offset);
                if (state_.volleyball_a) volleyball_block_bounces_ = 0;
                sounds |= sound_paddle | (i == 0 ? event_player1_hit : event_player2_hit);
                break;
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        const int face = state_.hockey ? hockey_paddle_face(i == 0 ? hockey_outer_left : hockey_outer_right, i == 1)
                                       : (i == 0 ? paddle_left + ball_radius : paddle_right - ball_radius);
        const bool crosses = i == 0 ? state_.ball_vx < 0 && old_x >= face && state_.ball_x <= face
                                    : state_.ball_vx > 0 && old_x <= face && state_.ball_x >= face;
        const int offset = state_.ball_y - state_.paddle_y[i];
        const int top = swept_top(i);
        const int bottom = swept_bottom(i);
        const int ball_y = hockey_y(state_.ball_y);
        const bool overlaps = ball_y + 3 > top && ball_y - 2 < bottom;
        if (i == 0 ? old_x > face : old_x < face) paddle_missed_[i] = false;
        if (!tennis_spawning_ && crosses && !overlaps) paddle_missed_[i] = true;
        if (!tennis_spawning_ && crosses && overlaps && !paddle_missed_[i]) {
            state_.ball_x = 2 * face - state_.ball_x;
            state_.ball_vx = -state_.ball_vx;
            state_.ball_vy = paddle_rebound(i, offset);
            if (state_.volleyball_a) volleyball_block_bounces_ = 0;
            sounds |= sound_paddle | (i == 0 ? event_player1_hit : event_player2_hit);
        }
    }

    if (state_.hockey && !hockey_scoring_side_ && (state_.ball_y - ball_radius < hockey_goal_top ||
                          state_.ball_y + ball_radius > hockey_goal_bottom)) {
        const int left = hockey_wall_left + ball_radius, right = hockey_wall_right - ball_radius;
        if (state_.ball_vx < 0 && old_x >= left && state_.ball_x <= left) {
            state_.ball_x = 2 * left - state_.ball_x;
            state_.ball_vx = -state_.ball_vx;
            if (state_.hockey_a) state_.hockey_barrier_closed = true;
            sounds |= sound_wall;
        } else if (state_.ball_vx > 0 && old_x <= right && state_.ball_x >= right) {
            state_.ball_x = 2 * right - state_.ball_x;
            state_.ball_vx = -state_.ball_vx;
            if (state_.hockey_a) state_.hockey_barrier_closed = true;
            sounds |= sound_wall;
        }
    }

    // The renderer draws seven pixels across, centered at hockey_x(ball_x).
    // Widen before scaling: the ball can now travel beyond the court bounds.
    const std::int64_t display_x = 38 + static_cast<std::int64_t>(state_.ball_x) * 244 / 320;
    const std::int64_t moved_y = 21 + static_cast<std::int64_t>(state_.ball_y) * 188 / 240;
    if (state_.hockey && (moved_y + 3 <= 0 || moved_y - 2 >= height)) {
        score(0);
    } else if (display_x + 4 <= 0 || display_x - 3 >= width) {
        score(display_x < 0 ? 1 : 0);
    }
    return sounds;
}
}
