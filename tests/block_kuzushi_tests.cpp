#include "block_kuzushi.h"
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

int main() {
    using namespace ctg;
    static_assert(block_field_left == 32 && block_field_width == 256 && block_field_height == 240);
    static_assert(block_paddle_width == 24 && block_paddle_height == 4);
    static_assert(block_ball_width == 6 && block_ball_height == 4);
    static_assert(block_brick_width == 14 && block_brick_height == 6 && block_brick_pitch == 18);
    static_assert(block_bank_left == 36 && block_bank_left + 13 * block_brick_pitch + block_brick_width == 284);
        static_assert(block_bank_top == 42);
    BlockKuzushi game;
    CHECK(game.state().score == 0 && game.state().balls_remaining == 3 && game.state().serving);
    CHECK(game.state().paddle_x == 148 && game.state().ball_x == 157);
    for (bool brick : game.state().bricks) CHECK(brick);
    for (int i = 0; i < 200; ++i) game.step(-1, false);
    CHECK(game.state().paddle_x == block_field_left);
    CHECK(game.state().ball_x == block_field_left + 9);
    for (int i = 0; i < 200; ++i) game.step(1, false);
    CHECK(game.state().paddle_x == 264);
    CHECK(game.state().ball_x == 273);
    game.reset(5);
    CHECK(game.state().balls_remaining == 5);
    game.step(0, true);
    CHECK(!game.state().serving && game.state().balls_remaining == 4 && game.state().ball_y == block_field_top + block_cell + 1);
    game.step(0, true);
    CHECK(game.state().balls_remaining == 4);
    for (int i = 0; i < 2000 && !game.state().finished; ++i) game.step(0, game.state().serving);
    CHECK(game.state().score > 0);
    CHECK(game.state().balls_remaining < 5);
    game.reset(7);
    CHECK(game.state().balls_remaining == 7 && !game.state().finished);
    game.reset(42);
    CHECK(game.state().balls_remaining == 3);

    // The opening crosses the intact bank, bounces at the left wall, then travels down-right.
    {
        BlockKuzushi opening;
        opening.step(0, true);
        CHECK(opening.state().ball_x == 280 && opening.state().ball_y == 19);
        while (opening.state().ball_vx < 0) {
            opening.step(0, false);
            CHECK(opening.state().score == 0);
            for (bool brick : opening.state().bricks) CHECK(brick);
        }
        CHECK(opening.state().ball_x == block_field_left + 1);
        CHECK(opening.state().ball_y == 175);
        opening.step(0, false);
        CHECK(opening.state().ball_x > block_field_left + 1 && opening.state().ball_y > 175);
        auto& s = const_cast<BlockKuzushiState&>(opening.state());
        // A later ascent can hit the same bank normally.
        s.ball_x = block_bank_left; s.ball_y = block_bank_top + (block_rows - 1) * block_row_pitch + block_brick_height;
        s.ball_vx = 0; s.ball_vy = -1;
        opening.step(0, false);
        CHECK(s.score == 2 && !s.bricks[(block_rows - 1) * block_columns] && s.ball_vy > 0);
        s.ball_x = block_field_left; s.ball_y = block_field_height - 1; s.ball_vy = 1;
        opening.step(0, false);
        CHECK(s.serving && s.balls_remaining == 2);
        CHECK(s.ball_x == block_field_left && s.ball_y == block_field_top + block_cell);
        opening.step(0, true);
        CHECK(s.ball_x == block_field_left && s.ball_y > block_field_top + block_cell && s.ball_vx == 0 && s.ball_vy == 1);
        opening.reset();
        opening.step(0, true);
        CHECK(s.ball_x == 280 && s.ball_y == 19 && s.score == 0);
        opening.prepare();
        opening.step(0, true);
        CHECK(s.ball_x == 280 && s.ball_y == 19);
    }

    // Reset or loss during the pass must not leak brick immunity into later play.
    {
        BlockKuzushi match;
        match.step(0, true);
        match.reset();
        match.step(0, true);
        auto& s = const_cast<BlockKuzushiState&>(match.state());
        s.ball_x = block_field_left; s.ball_y = block_field_height - 1; s.ball_vy = 1;
        match.step(0, false);
        CHECK(s.serving);
        match.step(0, true);
        while (s.ball_y < block_bank_top + (block_rows - 1) * block_row_pitch + block_brick_height)
            match.step(0, false);
        s.ball_x = block_bank_left; s.ball_y = block_bank_top + block_brick_height;
        s.ball_vx = 0; s.ball_vy = -1;
        match.step(0, false);
        CHECK(s.score == 8 && !s.bricks[0] && s.ball_vy == 1);
    }
    // A paddle return ends the opening flight and restores normal rebound speed.
    {
        BlockKuzushi match;
        match.step(0, true);
        auto& s = const_cast<BlockKuzushiState&>(match.state());
        s.ball_x = s.paddle_x + 9; s.ball_y = block_paddle_y - block_ball_height;
        match.step(0, false);
        CHECK(s.ball_vy == -2 && (s.ball_vx == -1 || s.ball_vx == 1));
    }

    // Subsequent serves preserve the lost trajectory, independently of paddle movement.
    for (int vx : {-3, -1, 1, 3}) for (int vy : {1, 2, 3}) for (int x : {33, 100, 200, 281}) {
        BlockKuzushi match;
        match.step(0, true);
        auto& s = const_cast<BlockKuzushiState&>(match.state());
        // End the special opening flight before setting a normal in-play trajectory.
        s.ball_x = s.paddle_x + 9; s.ball_y = block_paddle_y - block_ball_height;
        match.step(0, false);
        s.ball_x = x; s.ball_y = block_field_height - 1; s.ball_vx = vx; s.ball_vy = vy;
        match.step(0, false);
        CHECK(s.serving && !s.finished && s.ball_y == block_field_top + block_cell);
        const int lost_x = s.ball_x, lost_vx = s.ball_vx;
        CHECK(lost_x >= block_field_left && lost_x <= block_field_left + block_field_width - block_ball_width);
        CHECK(s.ball_vy == vy);
        const auto bricks = s.bricks;
        const auto score = s.score;
        match.step(-1, false);
        match.step(1, false);
        CHECK(s.ball_x == lost_x && s.ball_y == block_field_top + block_cell && s.ball_vx == lost_vx && s.ball_vy == vy);
        match.step(0, true);
        CHECK(!s.serving && s.ball_vy == vy);
        while (s.ball_y < block_bank_top + (block_rows - 1) * block_row_pitch + block_brick_height) {
            CHECK(s.score == score && s.bricks == bricks);
            match.step(0, false);
        }
        CHECK(s.score == score && s.bricks == bricks);
        s.ball_x = block_bank_left; s.ball_y = block_bank_top + block_brick_height;
        s.ball_vx = 0; s.ball_vy = -1;
        match.step(0, false);
        CHECK(s.score == score + 8 && !s.bricks[0]);
    }

    // A miss during the opening retains its fractional 5:8 slope on the next serve.
    {
        BlockKuzushi match;
        match.step(0, true);
        auto& s = const_cast<BlockKuzushiState&>(match.state());
        s.ball_x = 120; s.ball_y = block_field_height - 1;
        match.step(0, false);
        CHECK(s.serving && s.ball_vx == -2 && s.ball_vy == 1);
        const int x = s.ball_x;
        match.step(0, true);
        for (int i = 0; i < 3; ++i) match.step(0, false);
        CHECK(s.ball_x == x - 8 && s.ball_y == block_field_top + block_cell + 5);
        match.reset();
        match.step(0, true);
        CHECK(s.ball_x == 280 && s.ball_y == 19 && s.ball_vx == -2 && s.ball_vy == 1);
    }
    // A position outside the field is clamped before displaying the next serve.
    for (int x : {block_field_left - 5, block_field_left + block_field_width + 5}) {
        BlockKuzushi match;
        match.step(0, true);
        auto& s = const_cast<BlockKuzushiState&>(match.state());
        s.ball_x = x; s.ball_y = block_field_height - 1; s.ball_vx = 0; s.ball_vy = 1;
        match.step(0, false);
        CHECK(s.serving && s.ball_x == (x < block_field_left ? block_field_left : block_field_left + block_field_width - block_ball_width));
    }

    // Infinite serves retain the allocation, including when enabled on the last ball.
    for (unsigned balls : {3u, 5u, 7u}) {
        BlockKuzushi match; match.prepare(balls);
        auto& s = const_cast<BlockKuzushiState&>(match.state());
        for (unsigned i = 0; i < balls + 3; ++i) {
            match.step(0, true, true);
            CHECK(!s.serving && !s.finished && s.balls_remaining == balls);
            s.ball_x = block_field_left; s.ball_y = block_field_height - 1; s.ball_vx = 0; s.ball_vy = 1;
            match.step(0, false, true);
            CHECK(s.serving && !s.finished && s.balls_remaining == balls);
        }
        match.step(0, true);
        CHECK(s.balls_remaining == balls - 1);
    }
    {
        BlockKuzushi match; auto& s = const_cast<BlockKuzushiState&>(match.state());
        s.balls_remaining = 1; match.step(0, true);
        CHECK(s.balls_remaining == 0);
        s.ball_x = block_field_left; s.ball_y = block_field_height - 1; s.ball_vx = 0; s.ball_vy = 1;
        match.step(0, false, true); CHECK(s.serving && !s.finished);
        match.step(0, true, true); CHECK(!s.serving && s.balls_remaining == 0);
        s.ball_y = block_field_height - 1; s.ball_vy = 1;
        match.step(0, false, true); CHECK(s.serving && !s.finished);
        match.step(0, false); CHECK(s.finished && s.balls_remaining == 0);
    }

    // Each allocation includes the in-play ball until it is served, not until it is lost.
    for (unsigned balls : {3u, 5u, 7u}) {
        BlockKuzushi match;
        match.prepare(balls);
        for (unsigned remaining = balls; remaining > 0; --remaining) {
            CHECK(match.state().serving && match.state().balls_remaining == remaining);
            match.step(0, false);
            CHECK(match.state().balls_remaining == remaining);
            match.step(0, true);
            CHECK(!match.state().serving && !match.state().finished && match.state().balls_remaining == remaining - 1);
            match.step(0, true);
            CHECK(match.state().balls_remaining == remaining - 1);
            auto& active = const_cast<BlockKuzushiState&>(match.state());
            active.ball_x = block_field_left; active.ball_y = block_field_height - 1; active.ball_vx = 0; active.ball_vy = 1;
            match.step(0, false);
            CHECK(match.state().finished == (remaining == 1));
            CHECK(match.state().serving == (remaining != 1));
        }
        match.step(0, true);
        CHECK(match.state().finished && match.state().balls_remaining == 0);
    }
    {
        BlockKuzushi match;
        auto& state = const_cast<BlockKuzushiState&>(match.state());
        state.score = 42; match.reset(5);
        CHECK(state.score == 0 && state.previous_score == 42 && state.balls_remaining == 5);
        match.prepare(7);
        CHECK(state.previous_score == 42 && state.score == 0 && state.balls_remaining == 7);
        state.score = 3; match.reset();
        CHECK(state.previous_score == 3 && state.score == 0);
        match.reset(); CHECK(state.previous_score == 0);
        state.balls_remaining = 0; match.step(0, true);
        CHECK(state.serving && !state.finished && state.balls_remaining == 0);
    }

    // Check every ball position against every individual brick, including both edges and gaps.
    for (int row = 0; row < 6; ++row) for (int col = 0; col < 14; ++col) {
        for (int x = 32; x <= 288 - block_ball_width; ++x) {
            game.reset();
            auto& collision = const_cast<BlockKuzushiState&>(game.state());
            collision.bricks.fill(false);
            collision.bricks[row * 14 + col] = true;
            collision.serving = false;
            collision.ball_x = x;
            collision.ball_y = 42 + row * 8 + 6;
            collision.ball_vx = 0;
            collision.ball_vy = -1;
            game.step(0, false);
            const int left = 36 + col * 18;
            const bool hit = x < left + 14 && x + block_ball_width > left;
            CHECK(collision.bricks[row * 14 + col] == !hit);
            CHECK(collision.score == (hit ? static_cast<unsigned>(row < 2 ? 8 : row < 4 ? 4 : 2) : 0u));
            CHECK(collision.ball_vy == (hit ? 1 : -1));
        }
    }
    // The paddle catches any overlap, including its newly extended right edge.
    for (int x : {142, 143, 167, 168, 171, 172}) {
        game.reset();
        auto& collision = const_cast<BlockKuzushiState&>(game.state());
        collision.serving = false;
        collision.ball_x = x;
        collision.ball_y = block_paddle_y - block_ball_height;
        collision.ball_vx = 0;
        collision.ball_vy = 1;
        game.step(0, false);
        const bool hit = x >= 143 && x <= 171;
        CHECK(collision.ball_vy == (hit ? -1 : 1));
    }
    game.reset();

    // Isolate collision boundaries and the final brick without relying on timing.
    auto& s = const_cast<BlockKuzushiState&>(game.state());
    s.serving = false; s.ball_x = block_field_left; s.ball_y = 100; s.ball_vx = -1; s.ball_vy = -2;
    game.step(0, false);
    CHECK(s.ball_x == block_field_left && s.ball_vx == 1);
    s.ball_x = block_field_left; s.ball_y = block_field_top; s.ball_vx = 1; s.ball_vy = -2;
    game.step(0, false);
    CHECK(s.ball_y >= block_field_top && s.ball_vy == 2);
    s.bricks.fill(false); s.bricks[0] = true;
    s.ball_x = block_bank_left; s.ball_y = block_bank_top + block_brick_height;
    s.ball_vx = 1; s.ball_vy = -2;
    game.step(0, false);
    CHECK(!s.bricks[0] && s.score == 8 && s.ball_vy == 2);
    s.ball_x = s.paddle_x + 1; s.ball_y = block_paddle_y - block_ball_height;
    s.ball_vx = 1; s.ball_vy = 2;
    game.step(0, false);
    CHECK(s.ball_vy == -2 && s.ball_vx == -1);
    s.balls_remaining = 0; s.ball_y = block_field_height - 1; s.ball_vy = 2;
    game.step(0, false);
    CHECK(s.finished && !s.cleared && s.balls_remaining == 0);
    const auto score = s.score; game.step(0, true); CHECK(s.score == score && s.finished);
    game.reset();
    // Consume the opening before setting up later in-play collision scenarios.
    game.step(0, true);
    s.ball_x = s.paddle_x; s.ball_y = block_paddle_y - block_ball_height;
    game.step(0, false);
    s.ball_x = block_field_left; s.ball_y = block_field_height - 1; s.ball_vy = 1;
    game.step(0, false);
    // Clear both complete banks through real collisions, preserving the score and ball.
    s.serving = false; s.balls_remaining = 2;
    for (unsigned bank = 0; bank < 2; ++bank) {
        for (int row = 0; row < block_rows; ++row) for (int col = 0; col < block_columns; ++col) {
            s.ball_x = block_bank_left + col * block_brick_pitch;
            s.ball_y = block_bank_top + row * block_row_pitch + block_brick_height;
            s.ball_vx = 0; s.ball_vy = -1;
            game.step(0, false);
            CHECK(!s.bricks[row * block_columns + col]);
            if (bank == 1 && row == 0 && col == 0) {
                s.ball_x = s.paddle_x; s.ball_y = block_paddle_y - block_ball_height;
                s.ball_vx = 0; s.ball_vy = 1;
                game.step(0, false);
                CHECK(!s.bricks[0] && s.score == 400 && !s.rebuild_pending);
            }
        }
        CHECK(s.score == 392 * (bank + 1) && s.banks_cleared == bank + 1);
        CHECK(!s.finished && !s.serving && s.balls_remaining == 2);
        CHECK(s.cleared == (bank == 1) && s.rebuild_pending == (bank == 0));
        for (bool brick : s.bricks) CHECK(!brick);
        // Empty space, a paddle miss, and a lost ball do not trigger regeneration.
        s.ball_x = block_field_left; s.ball_y = 150; s.ball_vx = 0; s.ball_vy = 1;
        game.step(0, false);
        for (bool brick : s.bricks) CHECK(!brick);
        s.ball_x = block_field_left; s.ball_y = block_paddle_y - block_ball_height;
        game.step(0, false);
        for (bool brick : s.bricks) CHECK(!brick);
        s.ball_y = block_field_height - 1;
        game.step(0, false);
        CHECK(s.serving && !s.finished && s.balls_remaining == 2);
        game.step(0, true);
        CHECK(!s.serving && s.balls_remaining == 1);
        s.balls_remaining = 2;
        s.ball_x = s.paddle_x; s.ball_y = block_paddle_y - block_ball_height;
        s.ball_vx = 0; s.ball_vy = 1;
        game.step(0, false);
        CHECK(s.ball_vy == -1 && !s.rebuild_pending && s.score == 392 * (bank + 1));
        for (bool brick : s.bricks) CHECK(brick == (bank == 0));
    }
    s.balls_remaining = 0; s.ball_x = block_field_left; s.ball_y = block_field_height - 1; s.ball_vy = 1;
    game.step(0, false);
    CHECK(s.finished && s.cleared && s.score == 784);
    game.reset(5);
    CHECK(s.previous_score == 784 && s.score == 0 && s.banks_cleared == 0 && !s.rebuild_pending && !s.cleared);
    for (bool brick : s.bricks) CHECK(brick);
    // Reset while waiting for a return also discards the pending rebuild.
    s.bricks.fill(false); s.bricks[0] = true; s.serving = false;
    s.ball_x = block_bank_left; s.ball_y = block_bank_top + block_brick_height; s.ball_vx = 0; s.ball_vy = -1;
    game.step(0, false);
    CHECK(s.rebuild_pending);
    game.prepare(7);
    CHECK(!s.rebuild_pending && s.banks_cleared == 0 && s.balls_remaining == 7 && s.previous_score == 784);
    for (bool brick : s.bricks) CHECK(brick);
}
