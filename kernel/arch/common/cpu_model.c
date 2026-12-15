#include "cpu_model.h"

static int bitmap_is_well_formed(const dak_cpu_feature_bitmap *bitmap) {
    if (bitmap == NULL) return 0;
    if (bitmap->word_count == 0U) return bitmap->words == NULL;
    return bitmap->words != NULL;
}

static int bitmap_word_index(
    const dak_cpu_feature_bitmap *bitmap,
    uint64_t feature_id,
    size_t *out_index
) {
    if (!bitmap_is_well_formed(bitmap) || out_index == NULL) return 0;

    const uint64_t word_index = feature_id / UINT64_C(64);
#if SIZE_MAX < UINT64_MAX
    if (word_index > (uint64_t)SIZE_MAX) return 0;
#endif

    const size_t index = (size_t)word_index;
    if (index >= bitmap->word_count) return 0;

    *out_index = index;
    return 1;
}

int dak_cpu_feature_bitmap_required_words(
    uint64_t feature_count,
    size_t *out_word_count
) {
    if (out_word_count == NULL) return 0;

    const uint64_t words = feature_count / UINT64_C(64) +
        ((feature_count % UINT64_C(64)) != 0U ? UINT64_C(1) : UINT64_C(0));

#if SIZE_MAX < UINT64_MAX
    if (words > (uint64_t)SIZE_MAX) return 0;
#endif

    *out_word_count = (size_t)words;
    return 1;
}

int dak_cpu_feature_bitmap_bind(
    dak_cpu_feature_bitmap *bitmap,
    uint64_t *storage,
    size_t word_count
) {
    if (bitmap == NULL) return 0;
    if ((word_count == 0U) != (storage == NULL)) return 0;

    bitmap->words = storage;
    bitmap->word_count = word_count;

    for (size_t index = 0U; index < word_count; ++index) {
        storage[index] = UINT64_C(0);
    }

    return 1;
}

int dak_cpu_feature_bitmap_set(
    dak_cpu_feature_bitmap *bitmap,
    uint64_t feature_id
) {
    size_t word_index = 0U;
    if (!bitmap_word_index(bitmap, feature_id, &word_index)) return 0;

    const unsigned int bit_index = (unsigned int)(feature_id % UINT64_C(64));
    bitmap->words[word_index] |= UINT64_C(1) << bit_index;
    return 1;
}

int dak_cpu_feature_bitmap_clear(
    dak_cpu_feature_bitmap *bitmap,
    uint64_t feature_id
) {
    size_t word_index = 0U;
    if (!bitmap_word_index(bitmap, feature_id, &word_index)) return 0;

    const unsigned int bit_index = (unsigned int)(feature_id % UINT64_C(64));
    bitmap->words[word_index] &= ~(UINT64_C(1) << bit_index);
    return 1;
}

int dak_cpu_feature_bitmap_test(
    const dak_cpu_feature_bitmap *bitmap,
    uint64_t feature_id
) {
    size_t word_index = 0U;
    if (!bitmap_word_index(bitmap, feature_id, &word_index)) return -1;

    const unsigned int bit_index = (unsigned int)(feature_id % UINT64_C(64));
    return (bitmap->words[word_index] & (UINT64_C(1) << bit_index)) != 0U
        ? 1 : 0;
}

int dak_cpu_feature_bitmap_clear_all(dak_cpu_feature_bitmap *bitmap) {
    if (!bitmap_is_well_formed(bitmap)) return 0;

    for (size_t index = 0U; index < bitmap->word_count; ++index) {
        bitmap->words[index] = UINT64_C(0);
    }

    return 1;
}

int dak_cpu_architecture_is_known(dak_cpu_architecture architecture) {
    switch (architecture) {
    case DAK_CPU_ARCH_I386:
    case DAK_CPU_ARCH_X86_64:
    case DAK_CPU_ARCH_ARM32:
    case DAK_CPU_ARCH_AARCH64:
    case DAK_CPU_ARCH_RISCV32:
    case DAK_CPU_ARCH_RISCV64:
    case DAK_CPU_ARCH_LOONGARCH32:
    case DAK_CPU_ARCH_LOONGARCH64:
    case DAK_CPU_ARCH_POWERPC32:
    case DAK_CPU_ARCH_POWERPC64:
    case DAK_CPU_ARCH_S390X:
    case DAK_CPU_ARCH_MIPS32:
    case DAK_CPU_ARCH_MIPS64:
    case DAK_CPU_ARCH_SPARC32:
    case DAK_CPU_ARCH_SPARC64:
    case DAK_CPU_ARCH_ALPHA:
    case DAK_CPU_ARCH_E2K:
    case DAK_CPU_ARCH_HPPA64:
    case DAK_CPU_ARCH_MICROBLAZE:
    case DAK_CPU_ARCH_OPENRISC:
    case DAK_CPU_ARCH_XTENSA:
    case DAK_CPU_ARCH_AVR:
    case DAK_CPU_ARCH_HEXAGON:
        return 1;
    case DAK_CPU_ARCH_UNKNOWN:
    default:
        return 0;
    }
}

int dak_cpu_descriptor_validate(const dak_cpu_descriptor *descriptor) {
    if (descriptor == NULL) return 0;
    if (!dak_cpu_architecture_is_known(descriptor->architecture)) return 0;
    if (descriptor->byte_order != DAK_CPU_BYTE_ORDER_LITTLE &&
        descriptor->byte_order != DAK_CPU_BYTE_ORDER_BIG) return 0;
    if (descriptor->register_bits == 0U) return 0;
    if (!bitmap_is_well_formed(&descriptor->features)) return 0;
    if (descriptor->vendor[DAK_CPU_VENDOR_TEXT_CAPACITY - 1U] != '\0')
        return 0;
    if (descriptor->model[DAK_CPU_MODEL_TEXT_CAPACITY - 1U] != '\0')
        return 0;
    if (descriptor->base_frequency_hz != 0U &&
        descriptor->maximum_frequency_hz != 0U &&
        descriptor->maximum_frequency_hz < descriptor->base_frequency_hz)
        return 0;

    return 1;
}
