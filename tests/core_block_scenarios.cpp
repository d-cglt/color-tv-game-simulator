#include "core_test_harness.h"
#include "block_kuzushi.h"
#include "score_digits.h"
#include <chrono>
#include <filesystem>
#include <fstream>

namespace core_test {
namespace {
int digit_at(int x) {
    for (int digit = 0; digit < 10; ++digit) {
        bool match = true;
        for (int y = 0; y < 8; ++y) for (int col = 0; col < 4; ++col)
            if ((pixel(x + col * 2, 18 + y * 2) == 0xbdaaaa) != ((ctg::score_digits[digit][y] & (8u >> col)) != 0)) match = false;
        if (match) return digit;
    }
    return -1;
}
int score_at(int x) {
    const int a = digit_at(x), b = digit_at(x + 16), c = digit_at(x + 32);
    return a < 0 || b < 0 || c < 0 ? -1 : a * 100 + b * 10 + c;
}
}
int block_scenarios(ContentContext& context) {
    namespace fs = std::filesystem;
    const auto temp = fs::temp_directory_path() / ("ctg-block-test-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(temp));
    save_directory = temp.u8string(); save_available = true;
    start_game_value = "First"; demo_rotation_value = "Off"; direct_launch_lock_value = "Off";
    color_value = "On"; rf_filter_value = "Off";
    buttons = buttons2 = 0; keys.fill(false); axes = {{0, 0}};
    retro_init();
    context.bytes = {{'C', 'T', 'G', '1', 16, 0}};
    context.game = {}; context.game.data = context.bytes.data(); context.game.size = 5;
    CHECK(retro_load_game(&context.game)); retro_run();
    CHECK(pixel(0, 100) == 0xbdaaaa); // Preview exterior remains undimmed outside the menu.
    CHECK(pixel(ctg::block_bank_left, ctg::block_bank_top) == 0xef6157);
    CHECK(pixel(100, 200) == 0x000000);
    const auto baseline_menu = frame;
    analog_sensitivity_value = "400%"; digital_sensitivity_value = "25%";
    retro_run(); CHECK(same_menu(frame, baseline_menu));
    analog_sensitivity_value.clear(); digital_sensitivity_value.clear();
    // Change the only option from three to five balls and persist it.
    press(RETRO_DEVICE_ID_JOYPAD_DOWN); press(RETRO_DEVICE_ID_JOYPAD_RIGHT);
    const auto five_balls_menu = frame;
    retro_unload_game(); retro_deinit(); retro_init();
    buttons = 0; CHECK(retro_load_game(&context.game)); retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_DOWN); CHECK(same_menu(frame, five_balls_menu));
    { std::ifstream in(temp / "colortvgame-preferences", std::ios::binary);
      std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), {});
      CHECK(bytes.size() >= 165 && bytes[164] == 1); }
    press(RETRO_DEVICE_ID_JOYPAD_UP); press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(pixel(ctg::block_bank_left, ctg::block_bank_top) == 0xef6157);
    CHECK(pixel(150, ctg::block_paddle_y) == 0xbdaaaa);
    CHECK(pixel(157, ctg::block_paddle_y - ctg::block_ball_height) == 0);
    // Options are read live; invalid values revert to 100%, independently of the stick.
    digital_sensitivity_value = "25%"; buttons = 1u << RETRO_DEVICE_ID_JOYPAD_RIGHT;
    for (int i = 0; i < 4; ++i) retro_run();
    CHECK(pixel(151, ctg::block_paddle_y) == 0xbdaaaa && pixel(150, ctg::block_paddle_y) == 0);
    digital_sensitivity_value = "400%"; retro_run();
    CHECK(pixel(163, ctg::block_paddle_y) == 0xbdaaaa && pixel(162, ctg::block_paddle_y) == 0);
    digital_sensitivity_value = "401%"; retro_run();
    CHECK(pixel(166, ctg::block_paddle_y) == 0xbdaaaa && pixel(165, ctg::block_paddle_y) == 0);
    analog_sensitivity_value = "25%"; horizontal_axes[0] = 32767; buttons = 0;
    for (int i = 0; i < 4; ++i) retro_run();
    CHECK(pixel(169, ctg::block_paddle_y) == 0xbdaaaa && pixel(168, ctg::block_paddle_y) == 0);
    digital_sensitivity_value.clear(); analog_sensitivity_value.clear(); horizontal_axes[0] = 0;
    retro_reset(); retro_run(); press(RETRO_DEVICE_ID_JOYPAD_START);
    // Active horizontal analog overrides frontend-generated opposite digital input.
    horizontal_axes[0] = 32767; buttons = 1u << RETRO_DEVICE_ID_JOYPAD_LEFT; retro_run();
    CHECK(pixel(151, ctg::block_paddle_y) == 0xbdaaaa && pixel(148, ctg::block_paddle_y) == 0);
    horizontal_axes[0] = 12288; buttons = 0; retro_run();
    retro_set_controller_port_device(0, RETRO_DEVICE_NONE);
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    retro_run(); CHECK(pixel(151, ctg::block_paddle_y) == 0xbdaaaa && pixel(150, ctg::block_paddle_y) == 0);
    retro_run(); CHECK(pixel(152, ctg::block_paddle_y) == 0xbdaaaa && pixel(151, ctg::block_paddle_y) == 0);
    horizontal_axes[0] = 0; press(RETRO_DEVICE_ID_JOYPAD_START);
    const auto analog_paused = frame;
    horizontal_axes[0] = 32767; for (int i = 0; i < 5; ++i) retro_run();
    CHECK(frame == analog_paused);
    horizontal_axes[0] = 0;
    // Follow the opening ball to a centered return while holding the launch button.
    retro_reset(); buttons = 0; retro_run(); press(RETRO_DEVICE_ID_JOYPAD_START);
    ctg::BlockKuzushi feint_model; feint_model.prepare(5);
    buttons = 1u << RETRO_DEVICE_ID_JOYPAD_A; retro_run(); feint_model.step(0, true);
    bool centered_return = false;
    for (int i = 0; i < 400 && !centered_return; ++i) {
        const auto& s = feint_model.state();
        const int delta = s.ball_x + ctg::block_ball_width / 2 - (s.paddle_x + ctg::block_paddle_width / 2);
        const int direction = (delta > 1) - (delta < -1);
        buttons = (1u << RETRO_DEVICE_ID_JOYPAD_A) | (direction < 0 ? 1u << RETRO_DEVICE_ID_JOYPAD_LEFT : direction > 0 ? 1u << RETRO_DEVICE_ID_JOYPAD_RIGHT : 0);
        centered_return = feint_model.step(direction, false); retro_run();
    }
    CHECK(centered_return);
    buttons = 1u << RETRO_DEVICE_ID_JOYPAD_A;
    for (int i = 0; i < 4; ++i) { feint_model.step(0, false); retro_run(); }
    CHECK(pixel(feint_model.state().ball_x, feint_model.state().ball_y) == 0xbdaaaa);
    // A new press triggers the feint; pausing freezes it.
    buttons |= 1u << RETRO_DEVICE_ID_JOYPAD_Y; feint_model.step(0, true); retro_run();
    CHECK(pixel(feint_model.state().ball_x, feint_model.state().ball_y) == 0xbdaaaa);
    buttons = 0; feint_model.step(0, false); press(RETRO_DEVICE_ID_JOYPAD_START); const auto feint_paused = frame;
    for (int i = 0; i < 5; ++i) retro_run(); CHECK(frame == feint_paused);
    press(RETRO_DEVICE_ID_JOYPAD_START); feint_model.step(0, false); retro_run();
    CHECK(pixel(feint_model.state().ball_x, feint_model.state().ball_y) == 0xbdaaaa);
    retro_reset(); buttons = 0; retro_run(); press(RETRO_DEVICE_ID_JOYPAD_START);
    press(RETRO_DEVICE_ID_JOYPAD_RIGHT);
    CHECK(pixel(153, ctg::block_paddle_y) == 0xbdaaaa && pixel(150, ctg::block_paddle_y) == 0);
    press(RETRO_DEVICE_ID_JOYPAD_A);
    CHECK(pixel(160, ctg::block_paddle_y - ctg::block_ball_height) == 0);
    ctg::BlockKuzushi model; model.prepare(5);
    model.step(1, false); model.step(0, false); model.step(0, true);
    CHECK(pixel(model.state().ball_x, model.state().ball_y) == 0xbdaaaa);
    buttons = 0;
    for (int i = 0; i < 2000 && !model.state().serving; ++i) { model.step(0, false); retro_run(); }
    CHECK(model.state().serving && !model.state().finished);
    // Compare the waiting launch rectangle with the HUD alone, including any overlapping digits.
    const auto& waiting = model.state();
    CHECK(score_at(60) == static_cast<int>(waiting.score) && digit_at(240) == 4);
    const int positions[] = {60, 76, 92, 156, 172, 188, 240};
    const unsigned digits[] = {waiting.score / 100 % 10, waiting.score / 10 % 10, waiting.score % 10, 0, 0, 0, 4};
    for (int y = waiting.ball_y; y < waiting.ball_y + ctg::block_ball_height; ++y)
        for (int x = waiting.ball_x; x < waiting.ball_x + ctg::block_ball_width; ++x) {
            bool lit = false;
            for (int d = 0; d < 7; ++d)
                if (x >= positions[d] && x < positions[d] + 8 && y >= 18 && y < 34)
                    lit = (ctg::score_digits[digits[d]][(y - 18) / 2] & (8u >> ((x - positions[d]) / 2))) != 0;
            CHECK(pixel(x, y) == (lit ? 0xbdaaaau : 0u));
        }
    press(RETRO_DEVICE_ID_JOYPAD_A);
    model.step(0, false); model.step(0, true);
    CHECK(pixel(model.state().ball_x, model.state().ball_y) == 0xbdaaaa && digit_at(240) == 3);
    press(RETRO_DEVICE_ID_JOYPAD_START);
    auto paused = frame; buttons = 0; for (int i = 0; i < 5; ++i) retro_run(); CHECK(frame == paused);
    press(RETRO_DEVICE_ID_JOYPAD_START);
    // Repeated serve presses eventually exhaust five balls and reach the result menu.
    bool finished = false;
    for (int i = 0; i < 8000 && !finished; ++i) {
        buttons = (i % 4 == 0) ? 1u << RETRO_DEVICE_ID_JOYPAD_A : 0;
        retro_run();
        finished = pixel(75, 99) == 0x295166;
    }
    CHECK(finished);
    const int finished_score = score_at(60);
    CHECK(finished_score > 0 && digit_at(240) == 0);
    press(RETRO_DEVICE_ID_JOYPAD_A); // Restart from the result menu.
    CHECK(score_at(60) == 0 && score_at(156) == finished_score && digit_at(240) == 5);
    CHECK(pixel(ctg::block_bank_left, ctg::block_bank_top) == 0xef6157);
    CHECK(pixel(150, ctg::block_paddle_y) == 0xbdaaaa);
    retro_reset(); buttons = 0; retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_DOWN); CHECK(same_menu(frame, five_balls_menu));
    retro_unload_game();
    // The last selector entry is navigable and enters the same direct game.
    CHECK(retro_load_game(nullptr)); retro_run(); press(RETRO_DEVICE_ID_JOYPAD_UP);
    press(RETRO_DEVICE_ID_JOYPAD_A); press(RETRO_DEVICE_ID_JOYPAD_DOWN);
    CHECK(pixel(53, 130) == 0x295166);
    retro_unload_game();
    direct_launch_lock_value = "On"; buttons = 0;
    CHECK(retro_load_game(&context.game)); retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_B); CHECK(pixel(53, 98) == 0x295166);
    press(RETRO_DEVICE_ID_JOYPAD_START); press(RETRO_DEVICE_ID_JOYPAD_START);
    press(RETRO_DEVICE_ID_JOYPAD_UP); press(RETRO_DEVICE_ID_JOYPAD_A);
    CHECK(pixel(53, 98) == 0x295166);
    retro_unload_game(); direct_launch_lock_value = "Off"; buttons = 0;
    // A direct launch starts fresh, and menu preview frames never serve the real game.
    CHECK(retro_load_game(&context.game));
    const auto read_preferences = [&]() {
        std::ifstream file(temp / "colortvgame-preferences", std::ios::binary);
        return std::vector<unsigned char>((std::istreambuf_iterator<char>(file)), {});
    };
    const auto preferences_before = read_preferences();
    CHECK(!preferences_before.empty());
    for (int i = 0; i < 500; ++i) retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(score_at(60) == 0 && score_at(156) == 0 && digit_at(240) == 5);
    CHECK(pixel(157, ctg::block_paddle_y - ctg::block_ball_height) == 0);
    for (int i = 0; i < 30; ++i) retro_run();
    CHECK(digit_at(240) == 5);
    press(RETRO_DEVICE_ID_JOYPAD_A); CHECK(digit_at(240) == 4);
    press(RETRO_DEVICE_ID_JOYPAD_A); CHECK(digit_at(240) == 4);
    buttons = 0;
    for (int i = 0; i < 500 && score_at(60) == 0; ++i) { buttons = i < 20 ? 1u << RETRO_DEVICE_ID_JOYPAD_LEFT : ((i % 4 == 0) ? 1u << RETRO_DEVICE_ID_JOYPAD_A : 0); retro_run(); }
    buttons = 0;
    CHECK(score_at(60) > 0);
    press(RETRO_DEVICE_ID_JOYPAD_START);
    press(RETRO_DEVICE_ID_JOYPAD_DOWN); press(RETRO_DEVICE_ID_JOYPAD_A);
    const int previous_score = score_at(156);
    CHECK(previous_score > 0 && score_at(60) == 0 && digit_at(240) == 5);
    // Resetting again snapshots zero, not the higher previous score.
    retro_reset(); buttons = 0; retro_run();
    for (int i = 0; i < 500; ++i) retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(score_at(60) == 0 && score_at(156) == 0 && digit_at(240) == 5);
    press(RETRO_DEVICE_ID_JOYPAD_A); buttons = 0;
    for (int i = 0; i < 500 && score_at(60) == 0; ++i) { buttons = i < 20 ? 1u << RETRO_DEVICE_ID_JOYPAD_LEFT : ((i % 4 == 0) ? 1u << RETRO_DEVICE_ID_JOYPAD_A : 0); retro_run(); }
    buttons = 0;
    CHECK(score_at(60) > 0);
    retro_reset(); buttons = 0; retro_run();
    for (int i = 0; i < 500; ++i) retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(score_at(60) == 0 && score_at(156) > 0 && digit_at(240) == 5);
    retro_unload_game();
    const auto preferences_after = read_preferences();
    CHECK(preferences_before == preferences_after);
    CHECK(retro_load_game(&context.game)); buttons = 0; retro_run(); press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(score_at(60) == 0 && score_at(156) == 0 && digit_at(240) == 5);
    press(RETRO_DEVICE_ID_JOYPAD_A); buttons = 0;
    for (int i = 0; i < 500 && score_at(60) == 0; ++i) { buttons = i < 20 ? 1u << RETRO_DEVICE_ID_JOYPAD_LEFT : ((i % 4 == 0) ? 1u << RETRO_DEVICE_ID_JOYPAD_A : 0); retro_run(); }
    buttons = 0;
    CHECK(score_at(60) > 0);
    press(RETRO_DEVICE_ID_JOYPAD_START); press(RETRO_DEVICE_ID_JOYPAD_UP); press(RETRO_DEVICE_ID_JOYPAD_A);
    press(RETRO_DEVICE_ID_JOYPAD_B); // Select another game, then return to Block.
    press(RETRO_DEVICE_ID_JOYPAD_UP); press(RETRO_DEVICE_ID_JOYPAD_DOWN);
    press(RETRO_DEVICE_ID_JOYPAD_A); press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(score_at(60) == 0 && score_at(156) == 0 && digit_at(240) == 5);
    retro_unload_game();
    // Enable the diagnostic from the game menu and play more than the selected five balls.
    CHECK(retro_load_game(&context.game)); buttons = 0; retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_START);
    buttons = (1u << RETRO_DEVICE_ID_JOYPAD_L2) | (1u << RETRO_DEVICE_ID_JOYPAD_R2) | (1u << RETRO_DEVICE_ID_JOYPAD_START); retro_run(); buttons = 0; retro_run();
    for (int i = 0; i < 5; ++i) press(RETRO_DEVICE_ID_JOYPAD_DOWN);
    press(RETRO_DEVICE_ID_JOYPAD_A); press(RETRO_DEVICE_ID_JOYPAD_B);
    ctg::BlockKuzushi endless; endless.prepare(5);
    unsigned losses = 0;
    for (int i = 0; i < 12000 && losses < 7; ++i) {
        const bool serve = endless.state().serving && i % 2 == 0;
        const bool was_serving = endless.state().serving;
        endless.step(0, serve, true);
        buttons = serve ? 1u << RETRO_DEVICE_ID_JOYPAD_A : 0; retro_run();
        if (!was_serving && endless.state().serving) ++losses;
        CHECK(digit_at(240) == 5 && pixel(75, 99) != 0x295166);
    }
    CHECK(losses >= 7);
    buttons = 0; retro_reset(); retro_run(); press(RETRO_DEVICE_ID_JOYPAD_START);
    CHECK(digit_at(240) == 5); press(RETRO_DEVICE_ID_JOYPAD_A); CHECK(digit_at(240) == 5);
    retro_unload_game(); retro_deinit(); retro_init();
    CHECK(retro_load_game(&context.game)); buttons = 0; retro_run();
    for (int i = 0; i < 500; ++i) retro_run();
    press(RETRO_DEVICE_ID_JOYPAD_START); CHECK(digit_at(240) == 5);
    press(RETRO_DEVICE_ID_JOYPAD_A); CHECK(digit_at(240) == 5);
    buttons = (1u << RETRO_DEVICE_ID_JOYPAD_L2) | (1u << RETRO_DEVICE_ID_JOYPAD_R2) | (1u << RETRO_DEVICE_ID_JOYPAD_START); retro_run(); buttons = 0; retro_run();
    for (int i = 0; i < 5; ++i) press(RETRO_DEVICE_ID_JOYPAD_DOWN);
    press(RETRO_DEVICE_ID_JOYPAD_A); press(RETRO_DEVICE_ID_JOYPAD_B);
    retro_reset(); buttons = 0; retro_run(); press(RETRO_DEVICE_ID_JOYPAD_START);
    press(RETRO_DEVICE_ID_JOYPAD_A); CHECK(digit_at(240) == 4);
    retro_unload_game(); retro_deinit();
    std::error_code cleanup_error;
    fs::remove_all(temp, cleanup_error);
    if (cleanup_error) std::fprintf(stderr, "Block test cleanup failed: %s\n", cleanup_error.message().c_str());
    CHECK(!cleanup_error);
    save_available = false;
    return 0;
}
}
