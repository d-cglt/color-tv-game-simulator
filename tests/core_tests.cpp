#include "core_test_harness.h"

int main() {
    core_test::ContentContext context;
    core_test::MenuSnapshot snapshot;
    // Keep the original scenario order and frontend/core lifecycle transitions.
#define RUN_SCENARIO(name, ...) do { \
    std::fprintf(stderr, "Running %s\n", #name); \
    if (int result = core_test::name(__VA_ARGS__)) return result; \
} while (0)
    RUN_SCENARIO(boot_generator_scenarios, context);
    RUN_SCENARIO(demo_preview_scenarios, context);
    RUN_SCENARIO(gameplay_rendering_scenarios, context, snapshot);
    RUN_SCENARIO(menus_options_scenarios, context, snapshot);
    RUN_SCENARIO(persistence_selector_demo_scenarios, context);
    RUN_SCENARIO(video_rumble_scenarios, context);
    RUN_SCENARIO(direct_launch_lock_scenarios, context);
    RUN_SCENARIO(block_scenarios, context);
#undef RUN_SCENARIO
    return 0;
}
