#include "dak/runtime_capability.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RCC_GENERATED_SOURCE_CAP 8192u

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static int nonempty_bounded(const char *text, size_t maximum)
{
    const size_t length = bounded_length(text, maximum);
    return text != NULL && length > 0u && length < maximum;
}

static int valid_identifier(const char *text)
{
    size_t index;
    const size_t length = bounded_length(text, DUCK_RCC_TEXT_MAX);
    if (text == NULL || length == 0u || length >= DUCK_RCC_TEXT_MAX) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)text[index];
        if (!(isalnum(ch) || ch == (unsigned char)'.' ||
              ch == (unsigned char)'_' || ch == (unsigned char)'-')) return 0;
    }
    return 1;
}

static int option_contains(const char *options, const char *value)
{
    const size_t value_length = strlen(value);
    const char *cursor = options;
    while (cursor != NULL && *cursor != '\0') {
        const char *end = strchr(cursor, '|');
        const size_t item_length = end == NULL ? strlen(cursor) : (size_t)(end - cursor);
        if (item_length == value_length && memcmp(cursor, value, item_length) == 0) return 1;
        if (end == NULL) break;
        cursor = end + 1;
    }
    return 0;
}

int duck_rcc_validate_extension(const duck_rcc_extension_v1 *extension,
                                char *error, size_t error_capacity)
{
    uint32_t index;
    if (error != NULL && error_capacity > 0u) error[0] = '\0';
#define RCC_INVALID(message) do { \
    if (error != NULL && error_capacity > 0u) (void)snprintf(error, error_capacity, "%s", message); \
    return 0; \
} while (0)
    if (extension == NULL) RCC_INVALID("extension pointer is null");
    if (extension->abi_major != DUCK_RCC_ABI_MAJOR) RCC_INVALID("unsupported extension ABI major");
    if (extension->abi_minor > DUCK_RCC_ABI_MINOR) RCC_INVALID("extension ABI minor is newer than host");
    if (!valid_identifier(extension->extension_id)) RCC_INVALID("invalid extension identifier");
    if (!nonempty_bounded(extension->display_name, DUCK_RCC_TEXT_MAX)) RCC_INVALID("invalid extension display name");
    if (extension->settings == NULL || extension->setting_count == 0u ||
        extension->setting_count > DUCK_RCC_MAX_SETTINGS) RCC_INVALID("invalid setting count");
    for (index = 0u; index < extension->setting_count; ++index) {
        const duck_rcc_setting_v1 *setting = &extension->settings[index];
        uint32_t prior;
        if (!valid_identifier(setting->id)) RCC_INVALID("invalid setting identifier");
        if (!nonempty_bounded(setting->title, DUCK_RCC_TEXT_MAX)) RCC_INVALID("invalid setting title");
        if (!nonempty_bounded(setting->description, DUCK_RCC_TEXT_MAX)) RCC_INVALID("invalid setting description");
        if (!nonempty_bounded(setting->default_value, DUCK_RCC_TEXT_MAX)) RCC_INVALID("invalid setting default");
        if (!nonempty_bounded(setting->required_capability, DUCK_RCC_TEXT_MAX)) RCC_INVALID("invalid capability identifier");
        for (prior = 0u; prior < index; ++prior) {
            if (strcmp(extension->settings[prior].id, setting->id) == 0)
                RCC_INVALID("duplicate setting identifier");
        }
        if (setting->kind == DUCK_RCC_SETTING_TOGGLE) {
            if (strcmp(setting->default_value, "true") != 0 &&
                strcmp(setting->default_value, "false") != 0)
                RCC_INVALID("toggle default must be true or false");
        } else if (setting->kind == DUCK_RCC_SETTING_CHOICE) {
            if (!nonempty_bounded(setting->options, 512u) ||
                !option_contains(setting->options, setting->default_value))
                RCC_INVALID("choice default must be one of its options");
        } else if (setting->kind == DUCK_RCC_SETTING_INTEGER) {
            char *end = NULL;
            long value;
            if (setting->minimum > setting->maximum || setting->step <= 0)
                RCC_INVALID("invalid integer range");
            value = strtol(setting->default_value, &end, 10);
            if (end == setting->default_value || *end != '\0' ||
                value < setting->minimum || value > setting->maximum)
                RCC_INVALID("integer default is outside its range");
        } else {
            RCC_INVALID("unknown setting kind");
        }
    }
#undef RCC_INVALID
    return 1;
}

int duck_rcc_generate_headphones_source(char *output, size_t capacity,
                                        size_t *written)
{
    static const char generated[] =
        "#include <dak/runtime_capability.h>\n"
        "static const duck_rcc_setting_v1 settings[] = {\n"
        " { \"audio.headphones.equalizer\", \"Эквалайзер\", \"Профиль звучания; применяется только при наличии audio.equalizer.apply.\", \"Flat\", \"Flat|Warm|Vocal|Custom\", \"audio.equalizer.apply\", DUCK_RCC_SETTING_CHOICE, 0, 0, 1 },\n"
        " { \"audio.headphones.spatial\", \"Пространственный звук\", \"Предпочтение профиля; требует audio.spatial.apply.\", \"false\", \"\", \"audio.spatial.apply\", DUCK_RCC_SETTING_TOGGLE, 0, 1, 1 },\n"
        " { \"audio.headphones.anc\", \"Активное шумоподавление\", \"Сохраняет предпочтение; ANC включается только совместимым DSP/драйвером.\", \"false\", \"\", \"audio.anc.apply\", DUCK_RCC_SETTING_TOGGLE, 0, 1, 1 },\n"
        " { \"audio.headphones.mic_monitor\", \"Мониторинг микрофона\", \"Предпочтение sidetone; требуется audio.sidetone.apply.\", \"false\", \"\", \"audio.sidetone.apply\", DUCK_RCC_SETTING_TOGGLE, 0, 1, 1 },\n"
        " { \"audio.headphones.safe_volume\", \"Предпочитаемый предел громкости\", \"Пользовательский профиль 40–100; не меняет аппаратный усилитель.\", \"85\", \"\", \"audio.output.limit\", DUCK_RCC_SETTING_INTEGER, 40, 100, 1 },\n"
        " { \"audio.headphones.sample_rate\", \"Предпочитаемая частота\", \"Профиль 48/96/192 kHz; аудиосервер должен подтвердить формат.\", \"48000\", \"48000|96000|192000\", \"audio.format.negotiate\", DUCK_RCC_SETTING_CHOICE, 0, 0, 1 }\n"
        "};\n"
        "static const duck_rcc_extension_v1 extension = { DUCK_RCC_ABI_MAJOR, DUCK_RCC_ABI_MINOR, 6u, \"duck.rcc.headphones.advanced\", \"Расширенные настройки наушников\", settings };\n"
        "DUCK_RCC_EXPORT const duck_rcc_extension_v1 *duck_rcc_extension_entry_v1(void) { return &extension; }\n";
    const size_t required = sizeof(generated);
    if (written != NULL) *written = required - 1u;
    if (output == NULL || capacity < required) return -1;
    memcpy(output, generated, required);
    return 0;
}

int duck_rcc_allows_user_hot_activation(duck_rcc_layer layer,
                                        duck_rcc_risk risk,
                                        int requires_reboot,
                                        uint64_t requested_permissions)
{
    if (requires_reboot != 0 || risk != DUCK_RCC_RISK_LOW ||
        requested_permissions != UINT64_C(0)) return 0;
    return layer == DUCK_RCC_LAYER_SERVICE ||
           layer == DUCK_RCC_LAYER_SHELL ||
           layer == DUCK_RCC_LAYER_APPLICATION ||
           layer == DUCK_RCC_LAYER_GAME ||
           layer == DUCK_RCC_LAYER_SDK;
}
