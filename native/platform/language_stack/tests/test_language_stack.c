#include "dak/platform/language_stack.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", \
                __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_catalogue_is_complete_and_valid(void)
{
    size_t index;

    CHECK(duck_language_stack_count() == DUCK_LANGUAGE_STACK_LAYER_COUNT);
    CHECK(duck_language_stack_validate_current());

    for (index = 0U; index < duck_language_stack_count(); ++index) {
        const DuckLayerDescriptorV1 *layer = duck_language_stack_at(index);
        CHECK(layer != NULL);
        CHECK(layer->layer_id == (uint32_t)(index + 1U));
        CHECK(layer->abi_version == DUCK_LANGUAGE_STACK_ABI_VERSION);
        CHECK(layer->struct_size == (uint32_t)sizeof(*layer));
        CHECK(layer->primary_languages != 0U);
        CHECK(layer->name != NULL && layer->name[0] != '\0');
        CHECK(layer->qualification_gate != NULL &&
              layer->qualification_gate[0] != '\0');
        CHECK(duck_language_stack_find(layer->layer_id) == layer);
    }

    CHECK(duck_language_stack_at(duck_language_stack_count()) == NULL);
    CHECK(duck_language_stack_find(0U) == NULL);
    CHECK(duck_language_stack_find(20U) != NULL);
    CHECK(duck_language_stack_find(44U) != NULL);
    CHECK(duck_language_stack_find(45U) == NULL);
    return 1;
}

static int test_requested_language_matrix(void)
{
    static const struct Expected {
        uint32_t layer_id;
        uint32_t primary;
        uint32_t additional;
    } expected[] = {
        { DUCK_LAYER_BOOTLOADER, DUCK_LANG_ASSEMBLY, DUCK_LANG_C },
        { DUCK_LAYER_CPU_CONTEXT, DUCK_LANG_ASSEMBLY, DUCK_LANG_REAPER },
        { DUCK_LAYER_HAL, DUCK_LANG_C11, DUCK_LANG_REAPER },
        { DUCK_LAYER_MONOLITHIC_KERNEL, DUCK_LANG_REAPER, DUCK_LANG_C11 },
        { DUCK_LAYER_MICROKERNEL_COMPONENTS, DUCK_LANG_REAPER, DUCK_LANG_RUST },
        { DUCK_LAYER_SCHEDULER, DUCK_LANG_REAPER, DUCK_LANG_C11 },
        { DUCK_LAYER_MEMORY_MANAGER, DUCK_LANG_REAPER, DUCK_LANG_C11 | DUCK_LANG_ASSEMBLY },
        { DUCK_LAYER_SYSCALLS, DUCK_LANG_REAPER, DUCK_LANG_ASSEMBLY },
        { DUCK_LAYER_DEVICE_BUSES, DUCK_LANG_C11 | DUCK_LANG_RUST, DUCK_LANG_REAPER },
        { DUCK_LAYER_GPU_DRIVERS, DUCK_LANG_C | DUCK_LANG_RUST, DUCK_LANG_ASSEMBLY },
        { DUCK_LAYER_FILESYSTEMS, DUCK_LANG_REAPER, DUCK_LANG_C11 },
        { DUCK_LAYER_NETWORK_STACK, DUCK_LANG_REAPER | DUCK_LANG_RUST, DUCK_LANG_C11 },
        { DUCK_LAYER_PROCESSES_SERVICES, DUCK_LANG_REAPER | DUCK_LANG_RUST, DUCK_LANG_CPP },
        { DUCK_LAYER_COMPOSITOR_WM, DUCK_LANG_CPP, DUCK_LANG_RUST },
        { DUCK_LAYER_MORA_DESKTOP, DUCK_LANG_CPP, DUCK_LANG_REAPER },
        { DUCK_LAYER_SYSTEM_UTILITIES, DUCK_LANG_PYTYLIKI, DUCK_LANG_REAPER },
        { DUCK_LAYER_BUILD_TEST, DUCK_LANG_PYTYLIKI, DUCK_LANG_PYTHON },
        { DUCK_LAYER_GAME_RUNTIME, DUCK_LANG_CPP | DUCK_LANG_RUST, 0U },
        { DUCK_LAYER_AI_INFRASTRUCTURE, DUCK_LANG_CPP | DUCK_LANG_RUST, DUCK_LANG_PYTHON },
        { DUCK_LAYER_GPU_ABSTRACTION, DUCK_LANG_C11, DUCK_LANG_CPP | DUCK_LANG_REAPER },
        { DUCK_LAYER_DISPLAY_MANAGER, DUCK_LANG_RUST, DUCK_LANG_C11 },
        { DUCK_LAYER_GRAPHICS_RENDERER, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ZIG },
        { DUCK_LAYER_RENDERER_2D, DUCK_LANG_CPP, DUCK_LANG_RUST },
        { DUCK_LAYER_RENDERER_3D, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN },
        { DUCK_LAYER_COMPOSITOR, DUCK_LANG_RUST, DUCK_LANG_CPP | DUCK_LANG_C11 },
        { DUCK_LAYER_WINDOW_MANAGER, DUCK_LANG_RUST, DUCK_LANG_REAPER | DUCK_LANG_CPP },
        { DUCK_LAYER_MORA_SHELL, DUCK_LANG_REAPER, DUCK_LANG_CPP | DUCK_LANG_TYPESCRIPT },
        { DUCK_LAYER_DESKTOP_WIDGETS, DUCK_LANG_CPP, DUCK_LANG_REAPER | DUCK_LANG_QML },
        { DUCK_LAYER_ANIMATION_ENGINE, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_DART },
        { DUCK_LAYER_THEME_ENGINE, DUCK_LANG_REAPER, DUCK_LANG_TYPESCRIPT },
        { DUCK_LAYER_FONT_ENGINE, DUCK_LANG_C, DUCK_LANG_CPP },
        { DUCK_LAYER_INPUT_MANAGER, DUCK_LANG_C11, DUCK_LANG_RUST },
        { DUCK_LAYER_TOUCHSCREEN_MANAGER, DUCK_LANG_C11, DUCK_LANG_RUST },
        { DUCK_LAYER_ACCESSIBILITY_ENGINE, DUCK_LANG_CPP, DUCK_LANG_RUST },
        { DUCK_LAYER_NOTIFICATION_CENTER, DUCK_LANG_REAPER, DUCK_LANG_CPP },
        { DUCK_LAYER_SETTINGS_CENTER, DUCK_LANG_REAPER, DUCK_LANG_CSHARP | DUCK_LANG_CPP },
        { DUCK_LAYER_FILE_MANAGER, DUCK_LANG_CPP, DUCK_LANG_REAPER },
        { DUCK_LAYER_SYSTEM_MONITOR, DUCK_LANG_C11, DUCK_LANG_RUST },
        { DUCK_LAYER_APPLICATION_LAUNCHER, DUCK_LANG_REAPER, DUCK_LANG_CPP },
        { DUCK_LAYER_APP_SDK, DUCK_LANG_REAPER, DUCK_LANG_C | DUCK_LANG_CPP },
        { DUCK_LAYER_GUI_SCRIPTING, DUCK_LANG_LUA, DUCK_LANG_REAPER },
        { DUCK_LAYER_UI_AUTOMATION, DUCK_LANG_PYTHON, DUCK_LANG_REAPER },
        { DUCK_LAYER_VISUAL_EFFECTS, DUCK_LANG_CPP, DUCK_LANG_GLSL | DUCK_LANG_ODIN },
        { DUCK_LAYER_DESKTOP_3D, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN }
    };
    size_t index;

    CHECK(sizeof(expected) / sizeof(expected[0]) ==
          DUCK_LANGUAGE_STACK_LAYER_COUNT);

    for (index = 0U; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        const DuckLayerDescriptorV1 *layer =
            duck_language_stack_find(expected[index].layer_id);
        CHECK(layer != NULL);
        CHECK(layer->primary_languages == expected[index].primary);
        CHECK(layer->additional_languages == expected[index].additional);
    }

    return 1;
}

static int test_catalogue_rejects_malformed_external_data(void)
{
    DuckLayerDescriptorV1 copy[DUCK_LANGUAGE_STACK_LAYER_COUNT];
    const DuckLayerDescriptorV1 *first = duck_language_stack_at(0U);
    const DuckLayerDescriptorV1 *second = duck_language_stack_at(1U);

    CHECK(first != NULL && second != NULL);
    CHECK(!duck_language_stack_validate(NULL, 1U));
    CHECK(!duck_language_stack_validate(NULL, 0U));

    (void)memcpy(copy, first, sizeof(*first));
    (void)memcpy(copy + 1, second, sizeof(*second));
    CHECK(duck_language_stack_validate(copy, 2U));

    copy[0].primary_languages = 0U;
    CHECK(!duck_language_stack_validate(copy, 2U));

    (void)memcpy(copy, first, sizeof(*first));
    (void)memcpy(copy + 1, second, sizeof(*second));
    copy[0].additional_languages |= copy[0].primary_languages;
    CHECK(!duck_language_stack_validate(copy, 2U));

    (void)memcpy(copy, first, sizeof(*first));
    (void)memcpy(copy + 1, second, sizeof(*second));
    copy[1].layer_id = copy[0].layer_id;
    CHECK(!duck_language_stack_validate(copy, 2U));

    (void)memcpy(copy, first, sizeof(*first));
    copy[0].primary_languages |= (1U << 31);
    CHECK(!duck_language_stack_validate(copy, 1U));

    (void)memcpy(copy, first, sizeof(*first));
    copy[0].maturity = 99U;
    CHECK(!duck_language_stack_validate(copy, 1U));

    (void)memcpy(copy, first, sizeof(*first));
    copy[0].qualification_gate = "";
    CHECK(!duck_language_stack_validate(copy, 1U));

    CHECK(!duck_language_stack_validate(copy, DUCK_LANGUAGE_STACK_MAX_LAYERS + 1U));
    return 1;
}

static int test_maturity_labels_and_hardware_gate(void)
{
    const DuckLayerDescriptorV1 *gpu =
        duck_language_stack_find(DUCK_LAYER_GPU_DRIVERS);
    DuckLayerDescriptorV1 qualified;

    CHECK(strcmp(duck_language_name(DUCK_LANG_REAPER), "Reaper") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_C11), "C11") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_CPP), "C++") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_ZIG), "Zig") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_ODIN), "Odin") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_GLSL), "GLSL") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_DART), "Dart") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_TYPESCRIPT), "TypeScript") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_QML), "QML") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_CSHARP), "C#") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_LUA), "Lua") == 0);
    CHECK(strcmp(duck_language_name(0U), "unknown") == 0);
    CHECK(strcmp(duck_layer_maturity_name(DUCK_LAYER_HOST_TESTED), "host-tested") == 0);
    CHECK(strcmp(duck_layer_maturity_name(0U), "unknown") == 0);

    CHECK(gpu != NULL);
    CHECK(!duck_layer_is_hardware_qualified(gpu));

    qualified = *gpu;
    qualified.maturity = DUCK_LAYER_HARDWARE_QUALIFIED;
    CHECK(duck_layer_is_hardware_qualified(&qualified));

    qualified.maturity = DUCK_LAYER_RELEASE_VERIFIED;
    CHECK(duck_layer_is_hardware_qualified(&qualified));

    qualified.struct_size = 0U;
    CHECK(!duck_layer_is_hardware_qualified(&qualified));
    CHECK(!duck_layer_is_hardware_qualified(NULL));
    return 1;
}


static int test_graphics_desktop_catalogue(void)
{
    static const struct Expected {
        uint32_t id;
        uint32_t primary;
        uint32_t additional;
    } expected[] = {
        { DUCK_DESKTOP_GPU_ABSTRACTION, DUCK_LANG_C11, DUCK_LANG_CPP | DUCK_LANG_REAPER },
        { DUCK_DESKTOP_DISPLAY_MANAGER, DUCK_LANG_RUST, DUCK_LANG_C11 },
        { DUCK_DESKTOP_GRAPHICS_RENDERER, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ZIG },
        { DUCK_DESKTOP_RENDER_2D, DUCK_LANG_CPP, DUCK_LANG_RUST },
        { DUCK_DESKTOP_RENDER_3D, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN },
        { DUCK_DESKTOP_COMPOSITOR, DUCK_LANG_RUST, DUCK_LANG_CPP | DUCK_LANG_C11 },
        { DUCK_DESKTOP_WINDOW_MANAGER, DUCK_LANG_RUST, DUCK_LANG_REAPER | DUCK_LANG_CPP },
        { DUCK_DESKTOP_MORA_SHELL, DUCK_LANG_REAPER, DUCK_LANG_CPP | DUCK_LANG_TYPESCRIPT },
        { DUCK_DESKTOP_WIDGETS, DUCK_LANG_CPP, DUCK_LANG_REAPER | DUCK_LANG_QML },
        { DUCK_DESKTOP_ANIMATION_ENGINE, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_DART },
        { DUCK_DESKTOP_THEME_ENGINE, DUCK_LANG_REAPER, DUCK_LANG_TYPESCRIPT },
        { DUCK_DESKTOP_FONT_ENGINE, DUCK_LANG_C, DUCK_LANG_CPP },
        { DUCK_DESKTOP_INPUT_MANAGER, DUCK_LANG_C11, DUCK_LANG_RUST },
        { DUCK_DESKTOP_TOUCHSCREEN_MANAGER, DUCK_LANG_C11, DUCK_LANG_RUST },
        { DUCK_DESKTOP_ACCESSIBILITY_ENGINE, DUCK_LANG_CPP, DUCK_LANG_RUST },
        { DUCK_DESKTOP_NOTIFICATION_CENTER, DUCK_LANG_REAPER, DUCK_LANG_CPP },
        { DUCK_DESKTOP_SETTINGS_CENTER, DUCK_LANG_REAPER, DUCK_LANG_CSHARP | DUCK_LANG_CPP },
        { DUCK_DESKTOP_FILE_MANAGER, DUCK_LANG_CPP, DUCK_LANG_REAPER },
        { DUCK_DESKTOP_SYSTEM_MONITOR, DUCK_LANG_C11, DUCK_LANG_RUST },
        { DUCK_DESKTOP_APPLICATION_LAUNCHER, DUCK_LANG_REAPER, DUCK_LANG_CPP },
        { DUCK_DESKTOP_APP_SDK, DUCK_LANG_REAPER, DUCK_LANG_C | DUCK_LANG_CPP },
        { DUCK_DESKTOP_GUI_SCRIPTING, DUCK_LANG_LUA, DUCK_LANG_REAPER },
        { DUCK_DESKTOP_UI_AUTOMATION, DUCK_LANG_PYTHON, DUCK_LANG_REAPER },
        { DUCK_DESKTOP_VISUAL_EFFECTS, DUCK_LANG_CPP, DUCK_LANG_GLSL | DUCK_LANG_ODIN },
        { DUCK_DESKTOP_3D_DESKTOP, DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN }
    };
    size_t index;

    CHECK(sizeof(expected) / sizeof(expected[0]) == DUCK_LANGUAGE_STACK_DESKTOP_COUNT);
    CHECK(duck_desktop_stack_count() == DUCK_LANGUAGE_STACK_DESKTOP_COUNT);
    CHECK(DUCK_LANGUAGE_STACK_TOTAL_COUNT == 44U);
    CHECK(duck_desktop_stack_validate_current());
    CHECK(duck_language_stack_validate_all());
    for (index = 0U; index < duck_desktop_stack_count(); ++index) {
        const DuckLayerDescriptorV1 *item = duck_desktop_stack_at(index);
        CHECK(item != NULL);
        CHECK(item->layer_id == expected[index].id);
        CHECK(item->primary_languages == expected[index].primary);
        CHECK(item->additional_languages == expected[index].additional);
        CHECK(item->abi_version == DUCK_LANGUAGE_STACK_ABI_VERSION);
        CHECK(item->struct_size == (uint32_t)sizeof(*item));
        CHECK(item->maturity >= DUCK_LAYER_SPECIFIED);
        CHECK(item->maturity < DUCK_LAYER_HARDWARE_QUALIFIED);
        CHECK(item->evidence != NULL && item->evidence[0] != '\0');
        CHECK(item->qualification_gate != NULL && item->qualification_gate[0] != '\0');
        CHECK(duck_desktop_stack_find(item->layer_id) == item);
    }
    CHECK(duck_desktop_stack_at(duck_desktop_stack_count()) == NULL);
    CHECK(duck_desktop_stack_find(DUCK_LAYER_BOOTLOADER) == NULL);
    CHECK(duck_desktop_stack_find(45U) == NULL);
    CHECK(strcmp(duck_language_name(DUCK_LANG_TYPESCRIPT), "TypeScript") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_QML), "QML") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_CSHARP), "C#") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_ZIG), "Zig") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_ODIN), "Odin") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_DART), "Dart") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_LUA), "Lua") == 0);
    CHECK(strcmp(duck_language_name(DUCK_LANG_GLSL), "GLSL") == 0);
    return 1;
}

int main(void)
{
    CHECK(test_catalogue_is_complete_and_valid());
    CHECK(test_requested_language_matrix());
    CHECK(test_catalogue_rejects_malformed_external_data());
    CHECK(test_maturity_labels_and_hardware_gate());
    CHECK(test_graphics_desktop_catalogue());

    puts("Duck language-stack contracts: PASS");
    return 0;
}
