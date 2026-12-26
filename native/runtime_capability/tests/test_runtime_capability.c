#ifdef NDEBUG
#undef NDEBUG
#endif

#include "dak/runtime_capability.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char source[8192];
    char error[160];
    size_t written = 0u;
    duck_rcc_extension_entry_fn entry = NULL;
    (void)entry;

    assert(duck_rcc_generate_headphones_source(source, sizeof(source), &written) == 0);
    assert(written > 1000u);
    assert(source[written] == '\0');
    assert(strstr(source, "audio.headphones.anc") != NULL);
    assert(strstr(source, "duck_rcc_extension_entry_v1") != NULL);
    assert(duck_rcc_generate_headphones_source(source, 8u, &written) != 0);

    assert(duck_rcc_allows_user_hot_activation(DUCK_RCC_LAYER_APPLICATION,
        DUCK_RCC_RISK_LOW, 0, 0u));
    assert(duck_rcc_allows_user_hot_activation(DUCK_RCC_LAYER_SERVICE,
        DUCK_RCC_RISK_LOW, 0, 0u));
    assert(!duck_rcc_allows_user_hot_activation(DUCK_RCC_LAYER_KERNEL,
        DUCK_RCC_RISK_LOW, 0, 0u));
    assert(!duck_rcc_allows_user_hot_activation(DUCK_RCC_LAYER_APPLICATION,
        DUCK_RCC_RISK_MEDIUM, 0, 0u));
    assert(!duck_rcc_allows_user_hot_activation(DUCK_RCC_LAYER_APPLICATION,
        DUCK_RCC_RISK_LOW, 1, 0u));
    assert(!duck_rcc_allows_user_hot_activation(DUCK_RCC_LAYER_APPLICATION,
        DUCK_RCC_RISK_LOW, 0, 1u));

    {
        static const duck_rcc_setting_v1 settings[] = {
            { "audio.headphones.equalizer", "Equalizer", "EQ profile", "Flat",
              "Flat|Warm|Vocal", "audio.equalizer.apply",
              DUCK_RCC_SETTING_CHOICE, 0, 0, 1 }
        };
        duck_rcc_extension_v1 extension = {
            DUCK_RCC_ABI_MAJOR, DUCK_RCC_ABI_MINOR, 1u,
            "duck.rcc.test", "Test extension", settings
        };
        assert(duck_rcc_validate_extension(&extension, error, sizeof(error)));
        extension.abi_major = 99u;
        assert(!duck_rcc_validate_extension(&extension, error, sizeof(error)));
        assert(strstr(error, "ABI") != NULL);
        extension.abi_major = DUCK_RCC_ABI_MAJOR;
        extension.setting_count = DUCK_RCC_MAX_SETTINGS + 1u;
        assert(!duck_rcc_validate_extension(&extension, error, sizeof(error)));
        extension.setting_count = 2u;
        {
            static const duck_rcc_setting_v1 duplicates[] = {
                { "audio.headphones.equalizer", "Equalizer", "EQ profile", "Flat",
                  "Flat|Warm|Vocal", "audio.equalizer.apply",
                  DUCK_RCC_SETTING_CHOICE, 0, 0, 1 },
                { "audio.headphones.equalizer", "Equalizer copy", "Duplicate", "Flat",
                  "Flat|Warm|Vocal", "audio.equalizer.apply",
                  DUCK_RCC_SETTING_CHOICE, 0, 0, 1 }
            };
            extension.settings = duplicates;
            assert(!duck_rcc_validate_extension(&extension, error, sizeof(error)));
            assert(strstr(error, "duplicate") != NULL);
        }
        extension.settings = settings;
        extension.setting_count = 1u;
        {
            static const duck_rcc_setting_v1 invalid_choice[] = {
                { "audio.headphones.equalizer", "Equalizer", "EQ profile", "Unavailable",
                  "Flat|Warm|Vocal", "audio.equalizer.apply",
                  DUCK_RCC_SETTING_CHOICE, 0, 0, 1 }
            };
            extension.settings = invalid_choice;
            assert(!duck_rcc_validate_extension(&extension, error, sizeof(error)));
            assert(strstr(error, "default") != NULL);
        }
    }

    puts("Duck RCC runtime-capability tests passed.");
    return 0;
}
