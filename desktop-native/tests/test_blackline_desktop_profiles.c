#include "blackline_desktop_profiles.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t index;
    const dak_blackline_profile *first;

    assert(dak_blackline_profile_count() == (size_t)10U);
    assert(dak_blackline_profile_at(DAK_BLACKLINE_PROFILE_COUNT) == NULL);
    assert(dak_blackline_profile_find(NULL) == NULL);
    assert(dak_blackline_profile_find("") == NULL);
    assert(dak_blackline_profile_validate(NULL) == DAK_BLACKLINE_PROFILE_ISSUE_NULL);
    assert(fabs(dak_blackline_profile_contrast_ratio(UINT32_C(0x000000), UINT32_C(0xFFFFFF)) - 21.0) < 0.001);
    assert(dak_blackline_profile_contrast_ratio(UINT32_C(0xFF000000), UINT32_C(0xFFFFFF)) == 0.0);

    first = dak_blackline_profile_at(0U);
    assert(first != NULL);
    assert(strcmp(first->id, "mora-home") == 0);
    assert(dak_blackline_profile_find("dev-console") != NULL);
    assert(dak_blackline_profile_find("missing-profile") == NULL);

    for (index = 0U; index < dak_blackline_profile_count(); ++index) {
        const dak_blackline_profile *profile = dak_blackline_profile_at(index);
        size_t other;
        assert(profile != NULL);
        assert(dak_blackline_profile_validate(profile) == DAK_BLACKLINE_PROFILE_ISSUE_NONE);
        assert(profile->background == UINT32_C(0x050505));
        assert(profile->surface == UINT32_C(0x111111));
        assert(profile->raised == UINT32_C(0x1B1B1B));
        assert(profile->text == UINT32_C(0xF7F7F3));
        assert(profile->secondary == UINT32_C(0xD0D0CB));
        assert(profile->accent == UINT32_C(0xFFE600));
        assert(profile->on_accent == UINT32_C(0x050505));
        assert(profile->border == UINT32_C(0x303030));
        assert(profile->focus == UINT32_C(0xFFF26B));
        for (other = index + 1U; other < dak_blackline_profile_count(); ++other) {
            const dak_blackline_profile *candidate = dak_blackline_profile_at(other);
            assert(candidate != NULL);
            assert(strcmp(profile->id, candidate->id) != 0);
            assert(profile->layout != candidate->layout);
        }
    }

    return 0;
}
