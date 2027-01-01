#include "layer_matrix.h"

#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int test_catalogue_is_complete_and_stable(void) {
    CHECK(dak_layer_matrix_count() == 44u);

    for (uint32_t raw_id = (uint32_t)DAK_LAYER_BOOTLOADER;
         raw_id <= (uint32_t)DAK_LAYER_DESKTOP_3D; ++raw_id) {
        const dak_layer_profile_v1 *profile = dak_layer_matrix_get((dak_layer_id)raw_id);
        CHECK(profile != NULL);
        CHECK(profile->struct_size == sizeof(*profile));
        CHECK(profile->version == DAK_LAYER_MATRIX_VERSION);
        CHECK(profile->name != NULL && profile->name[0] != '\0');
        CHECK(profile->primary_count >= 1u);
        CHECK(profile->primary_count <= DAK_LAYER_LANGUAGE_CAPACITY);
        CHECK(profile->additional_count >= 1u);
        CHECK(profile->additional_count <= DAK_LAYER_LANGUAGE_CAPACITY);
        CHECK(profile->integration_gate_mask == DAK_LAYER_INTEGRATION_GATE_MASK);
        CHECK(profile->target_gate_mask == DAK_LAYER_TARGET_GATE_MASK);

        for (uint8_t index = 0u; index < profile->primary_count; ++index) {
            CHECK(dak_layer_language_name(profile->primary[index])[0] != '\0');
            CHECK(profile->primary[index] != DAK_LAYER_LANG_NONE);
        }
        for (uint8_t index = 0u; index < profile->additional_count; ++index) {
            CHECK(dak_layer_language_name(profile->additional[index])[0] != '\0');
            CHECK(profile->additional[index] != DAK_LAYER_LANG_NONE);
        }
    }

    CHECK(dak_layer_matrix_get((dak_layer_id)0) == NULL);
    CHECK(dak_layer_matrix_get((dak_layer_id)44) != NULL);
    CHECK(dak_layer_matrix_get((dak_layer_id)45) == NULL);
    return 1;
}

static int test_requested_language_assignments(void) {
    const dak_layer_profile_v1 *profile;

    profile = dak_layer_matrix_get(DAK_LAYER_BOOTLOADER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_ASSEMBLY);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C);

    profile = dak_layer_matrix_get(DAK_LAYER_CPU_MODES_CONTEXT);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_ASSEMBLY);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_MONOLITHIC_KERNEL);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C11);

    profile = dak_layer_matrix_get(DAK_LAYER_BUS_STORAGE);
    CHECK(profile->primary_count == 2u);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->primary[1] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_GPU_DRIVERS);
    CHECK(profile->primary_count == 2u);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C);
    CHECK(profile->primary[1] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_ASSEMBLY);

    profile = dak_layer_matrix_get(DAK_LAYER_SYSTEM_UTILITIES);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_PYTYLIKI);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_AI_INFRASTRUCTURE);
    CHECK(profile->primary_count == 2u);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->primary[1] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_PYTHON);

    CHECK(dak_layer_language_name(DAK_LAYER_LANG_REAPER)[0] == 'R');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_PYTYLIKI)[0] == 'P');

    static const struct GraphicsExpected {
        dak_layer_id id;
        dak_layer_language primary[2];
        uint8_t primary_count;
        dak_layer_language additional[2];
        uint8_t additional_count;
        uint8_t hardware_required;
    } graphics_expected[] = {
        { DAK_LAYER_GPU_ABSTRACTION, { DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_REAPER }, 2u, 1u },
        { DAK_LAYER_DISPLAY_MANAGER, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE }, 1u, 1u },
        { DAK_LAYER_GRAPHICS_RENDERER, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ZIG }, 2u, 1u },
        { DAK_LAYER_RENDERER_2D, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_RENDERER_3D, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ODIN }, 2u, 1u },
        { DAK_LAYER_COMPOSITOR, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_C11 }, 2u, 1u },
        { DAK_LAYER_WINDOW_MANAGER, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_CPP }, 2u, 0u },
        { DAK_LAYER_MORA_SHELL, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_TYPESCRIPT }, 2u, 0u },
        { DAK_LAYER_DESKTOP_WIDGETS, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_QML }, 2u, 0u },
        { DAK_LAYER_ANIMATION_ENGINE, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_DART }, 2u, 0u },
        { DAK_LAYER_THEME_ENGINE, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_TYPESCRIPT, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_FONT_ENGINE, { DAK_LAYER_LANG_C, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_INPUT_MANAGER, { DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, 1u },
        { DAK_LAYER_TOUCHSCREEN_MANAGER, { DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, 1u },
        { DAK_LAYER_ACCESSIBILITY_ENGINE, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_NOTIFICATION_CENTER, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_SETTINGS_CENTER, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CSHARP, DAK_LAYER_LANG_CPP }, 2u, 0u },
        { DAK_LAYER_FILE_MANAGER, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_SYSTEM_MONITOR, { DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_APPLICATION_LAUNCHER, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_APP_SDK, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_C, DAK_LAYER_LANG_CPP }, 2u, 0u },
        { DAK_LAYER_GUI_SCRIPTING, { DAK_LAYER_LANG_LUA, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_UI_AUTOMATION, { DAK_LAYER_LANG_PYTHON, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE }, 1u, 0u },
        { DAK_LAYER_VISUAL_EFFECTS, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_GLSL, DAK_LAYER_LANG_ODIN }, 2u, 1u },
        { DAK_LAYER_DESKTOP_3D, { DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE }, 1u, { DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ODIN }, 2u, 1u }
    };
    for (size_t index = 0u; index < sizeof(graphics_expected) / sizeof(graphics_expected[0]); ++index) {
        const struct GraphicsExpected *expected_layer = &graphics_expected[index];
        profile = dak_layer_matrix_get(expected_layer->id);
        CHECK(profile != NULL);
        CHECK(profile->primary_count == expected_layer->primary_count);
        CHECK(profile->additional_count == expected_layer->additional_count);
        CHECK(profile->physical_hardware_required == expected_layer->hardware_required);
        for (uint8_t language = 0u; language < profile->primary_count; ++language) {
            CHECK(profile->primary[language] == expected_layer->primary[language]);
        }
        for (uint8_t language = 0u; language < profile->additional_count; ++language) {
            CHECK(profile->additional[language] == expected_layer->additional[language]);
        }
    }

    CHECK(dak_layer_language_name(DAK_LAYER_LANG_ZIG)[0] == 'Z');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_ODIN)[0] == 'O');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_GLSL)[0] == 'G');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_DART)[0] == 'D');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_TYPESCRIPT)[0] == 'T');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_QML)[0] == 'Q');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_CSHARP)[0] == 'C');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_LUA)[0] == 'L');
    return 1;
}


static int test_detailed_mora_and_graphics_assignments(void) {
    const dak_layer_profile_v1 *profile;

    profile = dak_layer_matrix_get(DAK_LAYER_GPU_ABSTRACTION);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional_count == 2u);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_DISPLAY_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C11);

    profile = dak_layer_matrix_get(DAK_LAYER_GRAPHICS_RENDERER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional_count == 2u);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ZIG);

    profile = dak_layer_matrix_get(DAK_LAYER_RENDERER_2D);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_RENDERER_3D);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ODIN);

    profile = dak_layer_matrix_get(DAK_LAYER_COMPOSITOR);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_C11);

    profile = dak_layer_matrix_get(DAK_LAYER_WINDOW_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_MORA_SHELL);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_TYPESCRIPT);

    profile = dak_layer_matrix_get(DAK_LAYER_DESKTOP_WIDGETS);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_QML);

    profile = dak_layer_matrix_get(DAK_LAYER_ANIMATION_ENGINE);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_DART);

    profile = dak_layer_matrix_get(DAK_LAYER_THEME_ENGINE);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_TYPESCRIPT);

    profile = dak_layer_matrix_get(DAK_LAYER_FONT_ENGINE);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_INPUT_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_TOUCHSCREEN_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_ACCESSIBILITY_ENGINE);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_NOTIFICATION_CENTER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_SETTINGS_CENTER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CSHARP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_FILE_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_SYSTEM_MONITOR);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_APPLICATION_LAUNCHER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_APP_SDK);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_GUI_SCRIPTING);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_LUA);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_UI_AUTOMATION);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_PYTHON);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_VISUAL_EFFECTS);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_GLSL);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ODIN);

    profile = dak_layer_matrix_get(DAK_LAYER_3D_DESKTOP);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ODIN);

    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_ZIG), "Zig") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_ODIN), "Odin") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_QML), "QML") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_DART), "Dart") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_TYPESCRIPT), "TypeScript") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_GLSL), "GLSL") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_CSHARP), "C#") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_LUA), "Lua") == 0);
    return 1;
}

static int test_hardware_required_for_device_backends(void) {
    const dak_layer_profile_v1 *profile;

    profile = dak_layer_matrix_get(DAK_LAYER_GPU_ABSTRACTION);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_DISPLAY_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_INPUT_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_TOUCHSCREEN_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_VISUAL_EFFECTS);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_FILE_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 0u);
    return 1;
}


static int test_detailed_mora_and_graphics_assignments(void) {
    const dak_layer_profile_v1 *profile;

    profile = dak_layer_matrix_get(DAK_LAYER_GPU_ABSTRACTION);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional_count == 2u);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_DISPLAY_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C11);

    profile = dak_layer_matrix_get(DAK_LAYER_GRAPHICS_RENDERER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional_count == 2u);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ZIG);

    profile = dak_layer_matrix_get(DAK_LAYER_RENDERER_2D);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_RENDERER_3D);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ODIN);

    profile = dak_layer_matrix_get(DAK_LAYER_COMPOSITOR);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_C11);

    profile = dak_layer_matrix_get(DAK_LAYER_WINDOW_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_MORA_SHELL);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_TYPESCRIPT);

    profile = dak_layer_matrix_get(DAK_LAYER_DESKTOP_WIDGETS);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_QML);

    profile = dak_layer_matrix_get(DAK_LAYER_ANIMATION_ENGINE);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_DART);

    profile = dak_layer_matrix_get(DAK_LAYER_THEME_ENGINE);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_TYPESCRIPT);

    profile = dak_layer_matrix_get(DAK_LAYER_FONT_ENGINE);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_INPUT_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_TOUCHSCREEN_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_ACCESSIBILITY_ENGINE);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_NOTIFICATION_CENTER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_SETTINGS_CENTER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CSHARP);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_FILE_MANAGER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_SYSTEM_MONITOR);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);

    profile = dak_layer_matrix_get(DAK_LAYER_APPLICATION_LAUNCHER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_APP_SDK);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_CPP);

    profile = dak_layer_matrix_get(DAK_LAYER_GUI_SCRIPTING);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_LUA);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_UI_AUTOMATION);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_PYTHON);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_VISUAL_EFFECTS);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_GLSL);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ODIN);

    profile = dak_layer_matrix_get(DAK_LAYER_3D_DESKTOP);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[1] == DAK_LAYER_LANG_ODIN);

    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_ZIG), "Zig") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_ODIN), "Odin") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_QML), "QML") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_DART), "Dart") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_TYPESCRIPT), "TypeScript") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_GLSL), "GLSL") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_CSHARP), "C#") == 0);
    CHECK(strcmp(dak_layer_language_name(DAK_LAYER_LANG_LUA), "Lua") == 0);
    return 1;
}

static int test_hardware_required_for_device_backends(void) {
    const dak_layer_profile_v1 *profile;

    profile = dak_layer_matrix_get(DAK_LAYER_GPU_ABSTRACTION);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_DISPLAY_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_INPUT_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_TOUCHSCREEN_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_VISUAL_EFFECTS);
    CHECK(profile != NULL && profile->physical_hardware_required == 1u);

    profile = dak_layer_matrix_get(DAK_LAYER_FILE_MANAGER);
    CHECK(profile != NULL && profile->physical_hardware_required == 0u);
    return 1;
}

static int test_evidence_gates_do_not_promote_on_source_alone(void) {
    dak_layer_assessment_v1 result;
    const uint32_t contract_evidence = DAK_LAYER_EVIDENCE_SOURCE |
        DAK_LAYER_EVIDENCE_CONTRACT | DAK_LAYER_EVIDENCE_BUILD |
        DAK_LAYER_EVIDENCE_TEST;
    const uint32_t integration_evidence = contract_evidence |
        DAK_LAYER_EVIDENCE_ABI | DAK_LAYER_EVIDENCE_SAFETY;
    const uint32_t target_evidence = integration_evidence |
        DAK_LAYER_EVIDENCE_TARGET;

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER, 0u, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_SPECIFIED);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        DAK_LAYER_EVIDENCE_SOURCE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_SOURCE_PRESENT);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        contract_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_CONTRACT_TESTED);
    CHECK(result.missing_integration_evidence ==
        (DAK_LAYER_EVIDENCE_ABI | DAK_LAYER_EVIDENCE_SAFETY));

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        integration_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_INTEGRATED);
    CHECK(result.missing_target_evidence == DAK_LAYER_EVIDENCE_TARGET);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        target_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    return 1;
}

static int test_hardware_qualification_is_layer_specific(void) {
    dak_layer_assessment_v1 result;
    const uint32_t target_evidence = DAK_LAYER_INTEGRATION_GATE_MASK |
        DAK_LAYER_EVIDENCE_TARGET;

    CHECK(dak_layer_matrix_assess(DAK_LAYER_BUS_STORAGE,
        target_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    CHECK(result.missing_hardware_evidence == DAK_LAYER_EVIDENCE_HARDWARE);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_BUS_STORAGE,
        target_evidence | DAK_LAYER_EVIDENCE_HARDWARE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_HARDWARE_QUALIFIED);
    CHECK(result.missing_hardware_evidence == 0u);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_MORA_DESKTOP,
        target_evidence | DAK_LAYER_EVIDENCE_HARDWARE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    CHECK(result.missing_hardware_evidence == 0u);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_GPU_ABSTRACTION,
        target_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    CHECK(result.missing_hardware_evidence == DAK_LAYER_EVIDENCE_HARDWARE);
    CHECK(dak_layer_matrix_assess(DAK_LAYER_GPU_ABSTRACTION,
        target_evidence | DAK_LAYER_EVIDENCE_HARDWARE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_HARDWARE_QUALIFIED);
    return 1;
}

static int test_invalid_evidence_and_arguments_fail_closed(void) {
    dak_layer_assessment_v1 result;
    const uint32_t unknown_evidence = UINT32_C(1) << 31;

    CHECK(dak_layer_matrix_assess(DAK_LAYER_BOOTLOADER,
        unknown_evidence, &result) == DAK_LAYER_MATRIX_UNKNOWN_EVIDENCE);
    CHECK(result.maturity == DAK_LAYER_MATURITY_UNASSESSED);
    CHECK(dak_layer_matrix_assess((dak_layer_id)99, 0u, &result) == DAK_LAYER_MATRIX_UNKNOWN_LAYER);
    CHECK(dak_layer_matrix_assess(DAK_LAYER_BOOTLOADER, 0u, NULL) ==
        DAK_LAYER_MATRIX_INVALID_ARGUMENT);
    CHECK(dak_layer_maturity_name(DAK_LAYER_MATURITY_HARDWARE_QUALIFIED)[0] == 'h');
    return 1;
}

static int matches_profile(
    dak_layer_id id,
    dak_layer_language primary0,
    dak_layer_language primary1,
    uint8_t primary_count,
    dak_layer_language additional0,
    dak_layer_language additional1,
    uint8_t additional_count,
    uint8_t hardware_required
) {
    const dak_layer_profile_v1 *profile = dak_layer_matrix_get(id);
    if (profile == NULL) return 0;
    return profile->primary_count == primary_count &&
        profile->primary[0] == primary0 &&
        profile->primary[1] == primary1 &&
        profile->additional_count == additional_count &&
        profile->additional[0] == additional0 &&
        profile->additional[1] == additional1 &&
        profile->physical_hardware_required == hardware_required;
}

static int test_desktop_language_assignments(void) {
    CHECK(dak_layer_matrix_count() == 44u);
    CHECK(matches_profile(DAK_LAYER_GPU_ABSTRACTION,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_REAPER, 2u, 1u));
    CHECK(matches_profile(DAK_LAYER_DISPLAY_MANAGER,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, 1u, 1u));
    CHECK(matches_profile(DAK_LAYER_GRAPHICS_RENDERER,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ZIG, 2u, 1u));
    CHECK(matches_profile(DAK_LAYER_RENDERER_2D,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_RENDERER_3D,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ODIN, 2u, 1u));
    CHECK(matches_profile(DAK_LAYER_COMPOSITOR,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_C11, 2u, 1u));
    CHECK(matches_profile(DAK_LAYER_WINDOW_MANAGER,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_CPP, 2u, 0u));
    CHECK(matches_profile(DAK_LAYER_DESKTOP_SHELL_MORA,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_TYPESCRIPT, 2u, 0u));
    CHECK(matches_profile(DAK_LAYER_DESKTOP_WIDGETS,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_QML, 2u, 0u));
    CHECK(matches_profile(DAK_LAYER_ANIMATION_ENGINE,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_DART, 2u, 0u));
    CHECK(matches_profile(DAK_LAYER_THEME_ENGINE,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_TYPESCRIPT, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_FONT_ENGINE,
        DAK_LAYER_LANG_C, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_INPUT_MANAGER,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u, 1u));
    CHECK(matches_profile(DAK_LAYER_TOUCHSCREEN_MANAGER,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u, 1u));
    CHECK(matches_profile(DAK_LAYER_ACCESSIBILITY_ENGINE,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_NOTIFICATION_CENTER,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_SETTINGS_CENTER,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CSHARP, DAK_LAYER_LANG_CPP, 2u, 0u));
    CHECK(matches_profile(DAK_LAYER_FILE_MANAGER,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_SYSTEM_MONITOR,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_APPLICATION_LAUNCHER,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_APP_SDK,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C, DAK_LAYER_LANG_CPP, 2u, 0u));
    CHECK(matches_profile(DAK_LAYER_GUI_SCRIPTING,
        DAK_LAYER_LANG_LUA, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_UI_AUTOMATION,
        DAK_LAYER_LANG_PYTHON, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 1u, 0u));
    CHECK(matches_profile(DAK_LAYER_VISUAL_EFFECTS,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_GLSL, DAK_LAYER_LANG_ODIN, 2u, 1u));
    CHECK(matches_profile(DAK_LAYER_3D_DESKTOP,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ODIN, 2u, 1u));

    CHECK(dak_layer_language_name(DAK_LAYER_LANG_ZIG)[0] == 'Z');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_ODIN)[0] == 'O');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_TYPESCRIPT)[0] == 'T');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_QML)[0] == 'Q');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_DART)[0] == 'D');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_GLSL)[0] == 'G');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_LUA)[0] == 'L');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_CSHARP)[0] == 'C');
    return 1;
}

int main(void) {
    if (!test_catalogue_is_complete_and_stable() ||
        !test_requested_language_assignments() ||
        !test_detailed_mora_and_graphics_assignments() ||
        !test_hardware_required_for_device_backends() ||
        !test_evidence_gates_do_not_promote_on_source_alone() ||
        !test_hardware_qualification_is_layer_specific() ||
        !test_invalid_evidence_and_arguments_fail_closed() ||
        !test_desktop_language_assignments()) {
        return 1;
    }

    (void)puts("Duck layer matrix tests passed (44 layers)");
    return 0;
}
