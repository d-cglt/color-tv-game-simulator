#include "analog_motion.h"
#include "tennis_b.h"
#include "hockey_ball.h"
#include "shooting.h"
#include "racing.h"
#include "block_kuzushi.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

int main() {
    // Fixed-point fractions, deadzone, reversal and proportional deflection.
    int remainder = 0, sum = 0;
    for (int i = 0; i < 20; ++i) sum += ctg::analog_motion(16384, 8, remainder, 25);
    CHECK(sum == (16384 - 8192) * 8 * 25 * 20 / (24575 * 100));
    CHECK(ctg::analog_motion(8192, 8, remainder, 400) == 0 && remainder == 0);
    for (int i = 0; i < 3; ++i) CHECK(ctg::digital_motion(1, 1, 25, remainder) == 0);
    CHECK(ctg::digital_motion(-1, 1, 25, remainder) == 0 && remainder == -25);

    for (bool analog : {false, true}) for (int sensitivity : {25, 100, 400}) {
        const int frames = sensitivity == 25 ? 4 : 1;
        const int multiplier = sensitivity == 400 ? 4 : 1;
        ctg::TennisB rally;
        const auto start = rally.state().paddle_y;
        ctg::TennisInput input{};
        input.left = 1; input.right = -1;
        input.analog_sensitivity = input.digital_sensitivity = sensitivity;
        if (analog) input.analog = {{32767, -32767}};
        for (int i = 0; i < frames; ++i) rally.step(input);
        CHECK(rally.state().paddle_y[0] == start[0] + 8 * multiplier);
        CHECK(rally.state().paddle_y[1] == start[1] - 8 * multiplier);

        ctg::Shooting shooting;
        const int shooter = shooting.state().shooter_y, target = shooting.state().target_y;
        for (int i = 0; i < frames; ++i)
            shooting.step(1, false, 1, false, true, analog ? std::array<int, 2>{{32767, 32767}} : std::array<int, 2>{}, sensitivity, sensitivity);
        CHECK(shooting.state().shooter_y == shooter + 6 * multiplier);
        CHECK(shooting.state().target_y == target + 6 * multiplier);

        ctg::BlockKuzushi block;
        const int paddle = block.state().paddle_x;
        for (int i = 0; i < frames; ++i) block.step(1, false, false, analog ? 32767 : 0, sensitivity, sensitivity);
        CHECK(block.state().paddle_x == paddle + 3 * multiplier);

        ctg::Racing race;
        const int car = race.state().player.x;
        ctg::RacingInput steering{}; steering.right = true; steering.analog = analog; steering.steering = 32767;
        steering.analog_sensitivity = steering.digital_sensitivity = sensitivity;
        for (int i = 0; i < frames; ++i) race.step_preview(steering);
        CHECK(race.state().player.x == car + 6 * multiplier);
    }

    // A stick on one port and digital input on the other use different options.
    ctg::TennisB mixed;
    const auto mixed_start = mixed.state().paddle_y;
    ctg::TennisInput mixed_input{}; mixed_input.analog[0] = 32767; mixed_input.right = -1;
    mixed_input.analog_sensitivity = 25; mixed_input.digital_sensitivity = 400;
    mixed.step(mixed_input);
    CHECK(mixed.state().paddle_y[0] == mixed_start[0] + 2);
    CHECK(mixed.state().paddle_y[1] == mixed_start[1] - 32);

    // AI and automatic target ignore both settings.
    ctg::TennisB normal, scaled;
    ctg::TennisInput a{}; a.right = 1; a.human[1] = false;
    auto b = a; b.analog_sensitivity = 400; b.digital_sensitivity = 25; b.analog[1] = 32767;
    for (int i = 0; i < 5; ++i) { normal.step(a); scaled.step(b); }
    CHECK(normal.state().paddle_y[1] == scaled.state().paddle_y[1]);
    ctg::Shooting automatic1, automatic2;
    for (int i = 0; i < 5; ++i) {
        automatic1.step(0, false, 1, true, false);
        automatic2.step(0, false, 1, true, false, {{32767, 32767}}, 400, 25);
    }
    CHECK(automatic1.state().target_y == automatic2.state().target_y);
    CHECK(automatic1.state().shooter_y == automatic2.state().shooter_y);

    // Each racing port accumulates independently.
    ctg::Racing race; race.set_two_players(true);
    const int x1 = race.state().player.x, x2 = race.state().player2.x;
    ctg::RacingInput p1{}, p2{}; p1.right = true; p1.digital_sensitivity = 25;
    p2.analog = true; p2.steering = -32767; p2.analog_sensitivity = 25;
    for (int i = 0; i < 4; ++i) race.step_preview(p1, p2);
    CHECK(race.state().player.x == x1 + 6 && race.state().player2.x == x2 - 6);
    // At high speed the swept path catches crossing a narrow traffic hitbox.
    ctg::Racing collision;
    auto& state = const_cast<ctg::RacingState&>(collision.state());
    state.frames_remaining = ctg::Racing::duration_frames - 100;
    state.speed = state.selected_speed = 0;
    state.traffic[0].rect = {state.player.x + 16, state.player.y, 12, state.player.height};
    ctg::RacingInput fast{}; fast.right = true; fast.digital_sensitivity = 400;
    CHECK(collision.step(fast) & ctg::racing_collision);

    // A ball or shot can meet a paddle/target that crossed its path at 400%.
    ctg::BlockKuzushi block_collision;
    auto& bs = const_cast<ctg::BlockKuzushiState&>(block_collision.state());
    bs.serving = false; bs.ball_x = bs.paddle_x; bs.ball_y = ctg::block_paddle_y - ctg::block_ball_height;
    bs.ball_vx = 0; bs.ball_vy = 1;
    CHECK(block_collision.step(1, false, false, 0, 100, 400));

    ctg::Shooting shot_collision;
    shot_collision.set_options(false, {{false, true}});
    shot_collision.step(0, true);
    while (shot_collision.state().shot_x < 256) shot_collision.step(0, false);
    CHECK(shot_collision.step(0, false, 1, false, true, {}, 100, 400) & ctg::sound_paddle);

    // Ice hockey retains glide but its target velocity is scaled.
    ctg::TennisB ice_slow(false, true), ice_fast(false, true);
    ice_slow.set_ice_hockey(true); ice_fast.set_ice_hockey(true);
    ctg::TennisInput slow{}; slow.left = 1; slow.digital_sensitivity = 25;
    auto fast_ice = slow; fast_ice.digital_sensitivity = 400;
    const int ice_start = ice_slow.state().paddle_y[0];
    for (int i = 0; i < 4; ++i) { ice_slow.step(slow); ice_fast.step(fast_ice); }
    CHECK(ice_fast.state().paddle_y[0] - ice_start > ice_slow.state().paddle_y[0] - ice_start);

    // A centered stick must not discard a fast paddle's swept collision path.
    // The 100% control case deliberately remains a miss with the original endpoint check.
    for (int player : {0, 1}) for (int direction : {-1, 1}) for (int sensitivity : {100, 400}) for (int transition : {0, 1, 2}) {
        if (sensitivity == 100 && transition != 0) continue;
        ctg::TennisB ice(false, true);
        ice.set_ice_hockey(true);
        ice.set_options(false, {{true, true}});
        ctg::TennisInput drive{}; drive.analog[player] = direction * 32767;
        drive.analog_sensitivity = sensitivity; drive.digital_sensitivity = 100;
        auto& s = const_cast<ctg::TennisState&>(ice.state());
        for (int i = 0; i < 8; ++i) { s.paddle_y[player] = 120; ice.step(drive); }
        s.paddle_y[player] = 120; s.serve_wait = 0;
        const int face = ctg::hockey_paddle_face(player == 0 ? ctg::hockey_outer_left : ctg::hockey_outer_right, player == 1);
        s.ball_x = face + (player == 0 ? 2 : -2);
        s.ball_y = 120 - direction * 10;
        s.ball_vx = player == 0 ? -4 : 4; s.ball_vy = 0;
        ctg::TennisInput released{};
        released.analog_sensitivity = transition == 2 ? 100 : sensitivity; released.digital_sensitivity = 100;
        if (transition == 1) (player == 0 ? released.left : released.right) = -direction;
        const unsigned events = ice.step(released);
        CHECK(direction * (s.paddle_y[player] - 120) > 0);
        if (bool(events & ctg::sound_paddle) != (sensitivity == 400))
            std::fprintf(stderr, "player=%d direction=%d sensitivity=%d y=%d events=%u\n", player, direction, sensitivity, s.paddle_y[player], events);
        CHECK(bool(events & ctg::sound_paddle) == (sensitivity == 400));
        CHECK(bool(events & (player == 0 ? ctg::event_player1_hit : ctg::event_player2_hit)) == (sensitivity == 400));
    }

    // Supplying explicit 100% must match the default over mixed inputs.
    ctg::TennisB old_rally, default_rally;
    ctg::Shooting old_shooting, default_shooting;
    ctg::BlockKuzushi old_block, default_block;
    ctg::Racing old_race, default_race;
    for (int frame = 0; frame < 60; ++frame) {
        const int axis = frame % 3 ? 16384 : -20000;
        ctg::TennisInput ordinary{}; ordinary.analog[0] = axis;
        auto explicit_input = ordinary; explicit_input.analog_sensitivity = explicit_input.digital_sensitivity = 100;
        old_rally.step(ordinary); default_rally.step(explicit_input);
        CHECK(old_rally.state().paddle_y == default_rally.state().paddle_y);
        old_shooting.step(0, false, 0, false, true, {{axis, axis}});
        default_shooting.step(0, false, 0, false, true, {{axis, axis}}, 100, 100);
        CHECK(old_shooting.state().shooter_y == default_shooting.state().shooter_y && old_shooting.state().target_y == default_shooting.state().target_y);
        old_block.step(0, false, false, axis); default_block.step(0, false, false, axis, 100, 100);
        CHECK(old_block.state().paddle_x == default_block.state().paddle_x);
        ctg::RacingInput r{}; r.analog = true; r.steering = axis;
        auto explicit_r = r; explicit_r.analog_sensitivity = explicit_r.digital_sensitivity = 100;
        old_race.step_preview(r); default_race.step_preview(explicit_r);
        CHECK(old_race.state().player.x == default_race.state().player.x);
    }
    std::puts("sensitivity_tests passed");
    return 0;
}
