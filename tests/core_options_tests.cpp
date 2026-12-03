#include "libretro.h"
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return false; } } while (0)

namespace {
struct Expected {
    const char* key;
    const char* label;
    const char* description;
    std::vector<const char*> values;
    const char* default_value;
    const char* legacy;
};
const Expected expected[] = {
    {"colortvgame_color", "Color", "Display the rendered image in color or grayscale.",
     {"On", "Off"}, "On", "Color; On|Off"},
    {"colortvgame_rf_filter", "RF filter", "Approximate composite signal color and bandwidth artifacts.",
     {"Off", "On"}, "Off", "RF filter; Off|On"},
    {"colortvgame_rf_quality", "RF signal quality", "Lower quality adds color bleed and noise. No effect when the RF filter is off.",
     {"0%", "10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%", "100%"}, "100%",
     "RF signal quality (no effect when RF filter is off); 100%|0%|10%|20%|30%|40%|50%|60%|70%|80%|90%"},
    {"colortvgame_shooting_fire_sound", "Shooting fire sound", "Play a firing sound in Shooting gameplay and previews. Off matches the original console's silent firing.",
     {"On", "Off"}, "On", "Shooting fire sound; On|Off"},
    {"colortvgame_demo_sounds", "Demo sounds", "Play sounds during menu previews.",
     {"On", "Off"}, "On", "Demo sounds; On|Off"},
    {"colortvgame_stereo", "Stereo", "Pan positional game sounds across stereo channels.",
     {"No", "Yes"}, "No", "Stereo; No|Yes"},
    {"colortvgame_vibration", "Vibration", "Vibrate controllers during gameplay.",
     {"Off", "On"}, "Off", "Vibration; Off|On"},
    {"colortvgame_original_features", "Original features mode", "Restrict features to original consoles.",
     {"Off", "On"}, "Off", "Original features mode; Off|On"},
    {"colortvgame_rebound", "Rebound behavior", "Choose the approximate paddle rebound model for rally games and previews; does not affect Block Kuzushi.",
     {"Hit position", "Paddle movement"}, "Hit position", "Rebound behavior; Hit position|Paddle movement"},
    {"colortvgame_anti_stalemate", "Anti-stalemate",
     "Add a small vertical angle on the 3rd consecutive horizontal rebound.",
     {"On", "Off"}, "On", "Anti-stalemate; On|Off"},
    {"colortvgame_start_game", "Selected game at start", "Choose the initial game in the no-content selector.",
     {"Last used", "First", "Random"}, "Last used", "Selected game at start; Last used|First|Random"},
    {"colortvgame_direct_launch_lock", "Lock direct-launched game", "Restrict a direct .ctg session to its loaded game. No-content sessions are unaffected.",
     {"Off", "On"}, "Off", "Lock direct-launched game; Off|On"},
    {"colortvgame_demo_rotation", "Demo game rotation", "Rotate games while the selector is idle.",
     {"Random every 15 seconds", "Off", "Every 15 seconds"}, "Random every 15 seconds",
     "Demo game rotation; Random every 15 seconds|Off|Every 15 seconds"},
    {"colortvgame_generate_files", "Generate game files",
     "Generate CTG game files in system/Nintendo Color TV-Game. Files can be moved and used like ROMs. Select Generate, then resume the core.",
     {"Ready", "Generate"}, "Ready", "Generate game files; Ready|Generate"},
    {"colortvgame_analog_sensitivity", "Analog sensitivity", "Adjust gameplay analog movement speed.", {}, "100%", nullptr},
    {"colortvgame_dpad_sensitivity", "D-pad sensitivity", "Adjust gameplay digital movement speed.", {}, "100%", nullptr}
};
constexpr unsigned option_count = sizeof(expected) / sizeof(expected[0]);
static_assert(option_count == 16, "Golden option count");
bool equal(const char* actual, const char* golden) {
    return actual && std::strcmp(actual, golden) == 0;
}
struct Registration {
    unsigned command;
    const void* data;
};
std::vector<Registration> registrations;
unsigned reported_version = 0, queries = 0, support_calls = 0;
bool query_supported = true, write_version = true, support_valid = true, categories_supported = true;
bool environment(unsigned command, void* data) {
    if (command == RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME) {
        ++support_calls;
        support_valid = support_valid && data && *static_cast<bool*>(data);
        return true;
    }
    if (command == RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION) {
        ++queries;
        if (write_version) *static_cast<unsigned*>(data) = reported_version;
        return query_supported;
    }
    if (command == RETRO_ENVIRONMENT_SET_VARIABLES ||
        command == RETRO_ENVIRONMENT_SET_CORE_OPTIONS ||
        command == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2) {
        registrations.push_back({command, data});
        return command != RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2 || categories_supported;
    }
    return false;
}
template<class Definition>
bool modern(const Definition* definitions) {
    CHECK(definitions);
    for (unsigned i = 0; i < option_count; ++i) {
        const auto& d = definitions[i];
        const auto& e = expected[i];
        CHECK(equal(d.key, e.key));
        CHECK(equal(d.desc, e.label));
        CHECK(equal(d.info, e.description));
        CHECK(equal(d.default_value, e.default_value));
        for (unsigned j = 0; j < RETRO_NUM_CORE_OPTION_VALUES_MAX; ++j) {
            if (i >= option_count - 2 && j < 76) {
                const std::string value = std::to_string(25 + j * 5) + "%";
                CHECK(equal(d.values[j].value, value.c_str()));
            } else if (j < e.values.size()) CHECK(equal(d.values[j].value, e.values[j]));
            else CHECK(d.values[j].value == nullptr);
            CHECK(d.values[j].label == nullptr);
        }
    }
    const auto& end = definitions[option_count];
    CHECK(end.key == nullptr && end.desc == nullptr && end.info == nullptr && end.default_value == nullptr);
    for (const auto& value : end.values) CHECK(value.value == nullptr && value.label == nullptr);
    return true;
}
bool validate(const Registration& registration) {
    CHECK(registration.data);
    if (registration.command == RETRO_ENVIRONMENT_SET_VARIABLES) {
        const auto* variables = static_cast<const retro_variable*>(registration.data);
        for (unsigned i = 0; i < option_count; ++i) {
            CHECK(equal(variables[i].key, expected[i].key));
            if (i < option_count - 2) CHECK(equal(variables[i].value, expected[i].legacy));
            else {
                std::string legacy = std::string(expected[i].label) + "; 100%";
                for (int value = 25; value <= 400; value += 5) if (value != 100) legacy += "|" + std::to_string(value) + "%";
                CHECK(equal(variables[i].value, legacy.c_str()));
            }
        }
        CHECK(variables[option_count].key == nullptr && variables[option_count].value == nullptr);
    } else if (registration.command == RETRO_ENVIRONMENT_SET_CORE_OPTIONS) {
        CHECK(modern(static_cast<const retro_core_option_definition*>(registration.data)));
    } else {
        CHECK(registration.command == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2);
        const auto* options = static_cast<const retro_core_options_v2*>(registration.data);
        CHECK(options->categories);
        const char* keys[] = {"video", "audio", "controls", "gameplay"};
        const char* labels[] = {"Video", "Audio", "Input", "Gameplay"};
        for (unsigned i = 0; i < 4; ++i) {
            CHECK(equal(options->categories[i].key, keys[i]));
            CHECK(equal(options->categories[i].desc, labels[i]));
            CHECK(options->categories[i].info == nullptr);
        }
        CHECK(options->categories[4].key == nullptr && options->categories[4].desc == nullptr &&
              options->categories[4].info == nullptr);
        CHECK(modern(options->definitions));
        const char* categories[] = {"video", "video", "video", "audio", "audio", "audio",
                                    "controls", "gameplay", "gameplay", "gameplay", nullptr, nullptr, nullptr, nullptr, "controls", "controls", nullptr};
        for (unsigned i = 0; i <= option_count; ++i) {
            const auto& d = options->definitions[i];
            CHECK(d.desc_categorized == nullptr && d.info_categorized == nullptr);
            CHECK(categories[i] ? equal(d.category_key, categories[i]) : d.category_key == nullptr);
        }
    }
    return true;
}
bool run() {
    retro_set_environment(nullptr);
    CHECK(registrations.empty() && queries == 0 && support_calls == 0);
    struct Case { bool supported; bool writes; unsigned version; unsigned command; };
    const Case cases[] = {
        {false, false, 0, RETRO_ENVIRONMENT_SET_VARIABLES},
        {false, true, 2, RETRO_ENVIRONMENT_SET_VARIABLES},
        {true, true, 0, RETRO_ENVIRONMENT_SET_VARIABLES},
        {true, true, 1, RETRO_ENVIRONMENT_SET_CORE_OPTIONS},
        {true, true, 2, RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2},
        {true, true, 3, RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2},
        {true, true, std::numeric_limits<unsigned>::max(), RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2}
    };
    for (unsigned repeat = 0; repeat < 3; ++repeat) {
        categories_supported = repeat != 1;
        for (const auto& test : cases) {
            query_supported = test.supported;
            write_version = test.writes;
            reported_version = test.version;
            const auto previous_size = registrations.size();
            const auto previous_queries = queries;
            const auto previous_support = support_calls;
            retro_set_environment(environment);
            CHECK(queries == previous_queries + 1);
            CHECK(support_calls == previous_support + 1 && support_valid);
            CHECK(registrations.size() == previous_size + 1);
            CHECK(registrations.back().command == test.command);
            // Validate retained raw pointers after return and after other API versions registered.
            for (const auto& saved : registrations) CHECK(validate(saved));
            retro_set_environment(nullptr);
            CHECK(queries == previous_queries + 1 && support_calls == previous_support + 1);
            CHECK(registrations.size() == previous_size + 1);
            for (const auto& saved : registrations) CHECK(validate(saved));
        }
    }
    return true;
}
}
int main() {
    if (!run()) return 1;
    std::puts("core_options_tests passed");
    return 0;
}
