#include "dak/i18n/locale.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct translation_entry {
    const char *locale;
    const char *id;
    const char *value;
} translation_entry;

static const translation_entry TRANSLATIONS[] = {
    {"en", "settings.title", "Settings"},
    {"ru", "settings.title", "Настройки"},
    {"uk", "settings.title", "Налаштування"},
    {"zh-Hans", "settings.title", "设置"},
    {"ar", "settings.title", "الإعدادات"},
    {"fr", "common.save", "Enregistrer"}
};

static const char *lookup(void *context, const char *locale, const char *message_id)
{
    const translation_entry *entries = (const translation_entry *)context;
    size_t index;
    for (index = 0U; index < sizeof(TRANSLATIONS) / sizeof(TRANSLATIONS[0]); ++index) {
        if (strcmp(entries[index].locale, locale) == 0 &&
            strcmp(entries[index].id, message_id) == 0) return entries[index].value;
    }
    return NULL;
}

static int expect(int condition, const char *message)
{
    if (condition != 0) return 1;
    (void)fprintf(stderr, "FAIL: %s\n", message);
    return 0;
}

static const char *REGISTRY_TAGS[] = {
    "aa",
    "ab",
    "ace",
    "ach",
    "ada",
    "ady",
    "af",
    "agq",
    "ak",
    "alt",
    "am",
    "an",
    "ann",
    "apc",
    "ar",
    "arn",
    "as",
    "asa",
    "ast",
    "av",
    "awa",
    "ay",
    "az",
    "ba",
    "bal",
    "ban",
    "bas",
    "bik",
    "be",
    "bej",
    "bem",
    "bew",
    "bez",
    "bg",
    "bgc",
    "bgn",
    "bho",
    "bjn",
    "blo",
    "blt",
    "bm",
    "bn",
    "bo",
    "br",
    "brx",
    "bs",
    "bss",
    "bua",
    "bug",
    "byn",
    "ca",
    "cad",
    "cch",
    "ccp",
    "ce",
    "ceb",
    "cgg",
    "cho",
    "chr",
    "cic",
    "ckb",
    "co",
    "cop",
    "crh",
    "crs",
    "cs",
    "csw",
    "cu",
    "cv",
    "cy",
    "da",
    "dak",
    "dar",
    "dav",
    "de",
    "din",
    "dje",
    "doi",
    "dsb",
    "dty",
    "dua",
    "dv",
    "dyo",
    "dyu",
    "dz",
    "ebu",
    "ee",
    "efi",
    "el",
    "en",
    "eo",
    "es",
    "et",
    "eu",
    "ewo",
    "fa",
    "ff",
    "fi",
    "fil",
    "fo",
    "fon",
    "fr",
    "frr",
    "fur",
    "fuv",
    "fy",
    "ga",
    "gaa",
    "gd",
    "gez",
    "gl",
    "gn",
    "gon",
    "gsw",
    "gu",
    "guz",
    "gv",
    "ha",
    "haw",
    "he",
    "hi",
    "hnj",
    "hr",
    "hsb",
    "ht",
    "hu",
    "hy",
    "ia",
    "id",
    "ie",
    "ig",
    "ii",
    "io",
    "is",
    "it",
    "iu",
    "ja",
    "jbo",
    "jgo",
    "jmc",
    "jv",
    "ka",
    "kaa",
    "kab",
    "kaj",
    "kam",
    "kcg",
    "kde",
    "kea",
    "ken",
    "kgp",
    "khq",
    "ki",
    "kk",
    "kkj",
    "kl",
    "kln",
    "km",
    "kmb",
    "kn",
    "ko",
    "kok",
    "kpe",
    "kri",
    "ks",
    "ksb",
    "ksf",
    "ksh",
    "ku",
    "kw",
    "kxv",
    "ky",
    "la",
    "lag",
    "lb",
    "lbe",
    "lg",
    "lij",
    "lkt",
    "lld",
    "lmo",
    "ln",
    "lo",
    "lrc",
    "lt",
    "ltg",
    "lu",
    "luo",
    "luy",
    "lv",
    "mad",
    "mai",
    "mak",
    "mas",
    "mdf",
    "mer",
    "mfe",
    "mg",
    "mgh",
    "mgo",
    "mhn",
    "mi",
    "mic",
    "mk",
    "ml",
    "mn",
    "mni",
    "moh",
    "mr",
    "ms",
    "mt",
    "mua",
    "mus",
    "mwr",
    "my",
    "myv",
    "mzn",
    "naq",
    "nb",
    "nd",
    "nds",
    "ne",
    "nl",
    "nmg",
    "nn",
    "nnh",
    "no",
    "nqo",
    "nr",
    "nso",
    "nus",
    "nv",
    "ny",
    "nyn",
    "oc",
    "om",
    "or",
    "os",
    "osa",
    "pa",
    "pam",
    "pap",
    "pcm",
    "pis",
    "pl",
    "prg",
    "ps",
    "pt",
    "qu",
    "quc",
    "raj",
    "rhg",
    "rif",
    "rm",
    "rn",
    "ro",
    "rof",
    "ru",
    "rw",
    "rwk",
    "sa",
    "sah",
    "saq",
    "sat",
    "sbp",
    "sc",
    "scn",
    "sd",
    "sdh",
    "se",
    "seh",
    "ses",
    "sg",
    "shi",
    "shn",
    "si",
    "sid",
    "sk",
    "skr",
    "sl",
    "sma",
    "smj",
    "smn",
    "sms",
    "sn",
    "so",
    "sq",
    "sr",
    "ss",
    "ssy",
    "st",
    "su",
    "sv",
    "sw",
    "syr",
    "szl",
    "ta",
    "tcy",
    "te",
    "teo",
    "tet",
    "tg",
    "th",
    "ti",
    "tig",
    "tk",
    "tli",
    "tn",
    "to",
    "tok",
    "tpi",
    "tr",
    "trv",
    "trw",
    "ts",
    "tt",
    "tum",
    "twq",
    "tyv",
    "tzm",
    "udm",
    "ug",
    "uk",
    "ur",
    "uz",
    "vai",
    "ve",
    "vec",
    "vi",
    "vmw",
    "vo",
    "vun",
    "wa",
    "wae",
    "wal",
    "war",
    "wbp",
    "wo",
    "xh",
    "xnr",
    "xog",
    "yav",
    "yi",
    "yo",
    "yrl",
    "yue",
    "za",
    "zgh",
    "zh-Hans",
    "zu"
};

static int test_normalization(void)
{
    char output[DAK_I18N_LOCALE_TAG_MAX];
    int ok = 1;
    ok &= expect(dak_i18n_locale_normalize("eN-latn-us", output, sizeof(output)) == DAK_I18N_OK,
                 "mixed case BCP-47 tag is canonicalized");
    ok &= expect(strcmp(output, "en-Latn-US") == 0, "script and region casing");
    ok &= expect(dak_i18n_locale_normalize("ru-RU", output, sizeof(output)) == DAK_I18N_OK &&
                 strcmp(output, "ru") == 0, "legacy Russian alias");
    ok &= expect(dak_i18n_locale_normalize("zh-CN", output, sizeof(output)) == DAK_I18N_OK &&
                 strcmp(output, "zh-Hans") == 0, "legacy Chinese alias");
    ok &= expect(dak_i18n_locale_normalize("x_", output, sizeof(output)) == DAK_I18N_INVALID_TAG,
                 "invalid separators are rejected");
    ok &= expect(dak_i18n_locale_normalize("en-US", output, 2U) == DAK_I18N_BUFFER_TOO_SMALL,
                 "short output buffers are rejected");
    return ok;
}

static int test_direction_and_validation(void)
{
    int ok = 1;
    ok &= expect(dak_i18n_locale_is_valid("ar"), "language-only tag is valid");
    ok &= expect(dak_i18n_locale_is_valid("zh-Hans-CN"), "script and region tag is valid");
    ok &= expect(!dak_i18n_locale_is_valid("en--US"), "empty subtag is rejected");
    ok &= expect(!dak_i18n_locale_is_valid("1n"), "non-letter primary language is rejected");
    ok &= expect(!dak_i18n_locale_is_valid("en_US"), "underscore is not accepted in BCP-47");
    ok &= expect(dak_i18n_locale_direction("ar-EG") == DAK_I18N_DIRECTION_RTL, "Arabic is RTL");
    ok &= expect(dak_i18n_locale_direction("fa") == DAK_I18N_DIRECTION_RTL, "Persian is RTL");
    ok &= expect(dak_i18n_locale_direction("en-US") == DAK_I18N_DIRECTION_LTR, "English is LTR");
    return ok;
}

static int test_fallback_chain(void)
{
    char chain[DAK_I18N_LOCALE_CHAIN_MAX][DAK_I18N_LOCALE_TAG_MAX];
    size_t count = 0U;
    int ok = 1;
    ok &= expect(dak_i18n_locale_fallback_chain("zh-Hans-CN", "en", chain,
        DAK_I18N_LOCALE_CHAIN_MAX, &count) == DAK_I18N_OK, "fallback chain is built");
    ok &= expect(count == 4U, "fallback chain has exact, script parent, language parent and source");
    ok &= expect(strcmp(chain[0], "zh-Hans-CN") == 0, "exact tag has priority");
    ok &= expect(strcmp(chain[1], "zh-Hans") == 0, "script parent is next");
    ok &= expect(strcmp(chain[2], "zh") == 0, "language parent follows script parent");
    ok &= expect(strcmp(chain[3], "en") == 0, "source locale is last");
    ok &= expect(dak_i18n_locale_fallback_chain("en-US-u-ca-gregory", "en", chain,
        DAK_I18N_LOCALE_CHAIN_MAX, &count) == DAK_I18N_OK,
        "extension-bearing locale has a valid fallback chain");
    ok &= expect(count == 3U && strcmp(chain[0], "en-US-u-ca-gregory") == 0 &&
        strcmp(chain[1], "en-US") == 0 && strcmp(chain[2], "en") == 0,
        "Unicode extension is removed as one unit before region fallback");
    ok &= expect(dak_i18n_locale_fallback_chain("x-project", "en", chain,
        DAK_I18N_LOCALE_CHAIN_MAX, &count) == DAK_I18N_OK,
        "private-use-only tag is accepted");
    ok &= expect(count == 2U && strcmp(chain[0], "x-project") == 0 &&
        strcmp(chain[1], "en") == 0,
        "private-use-only tags do not create an invalid parent");
    return ok;
}

static int test_lookup_and_source_fallback(void)
{
    char output[64];
    char resolved[DAK_I18N_LOCALE_TAG_MAX];
    int ok = 1;
    ok &= expect(dak_i18n_translate("fr-CA", "en", "common.save", lookup,
        (void *)TRANSLATIONS, output, sizeof(output), resolved, sizeof(resolved)) == DAK_I18N_OK,
        "parent locale translation is resolved");
    ok &= expect(strcmp(output, "Enregistrer") == 0 && strcmp(resolved, "fr") == 0,
        "the parent catalog is reported as the source");
    ok &= expect(dak_i18n_translate("de", "en", "settings.title", lookup,
        (void *)TRANSLATIONS, output, sizeof(output), resolved, sizeof(resolved)) == DAK_I18N_OK,
        "missing locale falls back to source catalog");
    ok &= expect(strcmp(output, "Settings") == 0 && strcmp(resolved, "en") == 0,
        "English source is used explicitly");
    ok &= expect(dak_i18n_translate("de", "en", "missing.id", lookup,
        (void *)TRANSLATIONS, output, sizeof(output), resolved, sizeof(resolved)) == DAK_I18N_NOT_FOUND,
        "unknown message is not fabricated");
    return ok;
}

static int test_registry_tags(void)
{
    size_t index;
    for (index = 0U; index < sizeof(REGISTRY_TAGS) / sizeof(REGISTRY_TAGS[0]); ++index) {
        if (!dak_i18n_locale_is_valid(REGISTRY_TAGS[index])) {
            (void)fprintf(stderr, "FAIL: native C locale validator rejected registry tag %s\\n",
                          REGISTRY_TAGS[index]);
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    if (!test_registry_tags() || !test_normalization() || !test_direction_and_validation() ||
        !test_fallback_chain() || !test_lookup_and_source_fallback()) return EXIT_FAILURE;
    (void)puts("DAK i18n locale tests passed");
    return EXIT_SUCCESS;
}
