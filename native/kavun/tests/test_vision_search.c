#include "dak/kavun/vision_search.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static void test_search_requires_explicit_opt_in(void)
{
    dak_kavun_search_preferences preferences = { false, true, true, true, true };
    dak_kavun_search_plan plan = { DAK_KAVUN_SEARCH_REVERSE_IMAGE, true, true };

    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_DISABLED);
    assert(!plan.upload_derived_preview);
    assert(!plan.upload_original_photo);

    preferences.automatic_on_open = true;
    preferences.network_allowed = false;
    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_DISABLED);
    assert(!plan.upload_derived_preview);
    assert(!plan.upload_original_photo);
}

static void test_text_mode_never_uploads_photo(void)
{
    dak_kavun_search_preferences preferences = { true, true, false, false, true };
    dak_kavun_search_plan plan = { DAK_KAVUN_SEARCH_DISABLED, false, false };

    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_TEXT_QUERY);
    assert(!plan.upload_derived_preview);
    assert(!plan.upload_original_photo);
}

static void test_reverse_image_uses_derived_preview_only(void)
{
    dak_kavun_search_preferences preferences = { true, true, true, true, false };
    dak_kavun_search_plan plan = { DAK_KAVUN_SEARCH_DISABLED, false, false };

    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_REVERSE_IMAGE);
    assert(plan.upload_derived_preview);
    assert(!plan.upload_original_photo);
}

static void test_upload_waits_for_a_sanitized_preview(void)
{
    dak_kavun_search_preferences preferences = { true, true, true, false, true };
    dak_kavun_search_plan plan = { DAK_KAVUN_SEARCH_DISABLED, false, false };

    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_TEXT_QUERY);
    assert(!plan.upload_derived_preview);
    assert(!plan.upload_original_photo);

    preferences.local_description_available = false;
    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_DISABLED);
    assert(!plan.upload_derived_preview);
}
 
static void test_missing_description_disables_text_fallback(void)
{
    dak_kavun_search_preferences preferences = { true, true, false, false, false };
    dak_kavun_search_plan plan = { DAK_KAVUN_SEARCH_REVERSE_IMAGE, true, true };

    assert(dak_kavun_search_build_plan(&preferences, &plan));
    assert(plan.mode == DAK_KAVUN_SEARCH_DISABLED);
    assert(!plan.upload_derived_preview);
    assert(!plan.upload_original_photo);
}

static void test_candidate_validation_rejects_untrusted_fields(void)
{
    dak_kavun_search_candidate candidate = {
        "provider-1",
        "Silver ring",
        "https://cdn.example.test/results/1.webp",
        "https://example.test/item/1",
        940U
    };

    assert(dak_kavun_search_candidate_valid(&candidate));

    candidate.image_url = "http://cdn.example.test/image.jpg";
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.image_url = "https://user@cdn.example.test/image.jpg";
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.image_url = "https://.cdn.example.test/image.jpg";
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.image_url = "https://cdn.example.test/bad path.jpg";
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.image_url = "https://cdn.example.test/image.jpg";
    candidate.source_url = "javascript:alert(1)";
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.source_url = "https://example.test/item/1";
    candidate.provider_id = "provider id";
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.provider_id = "provider-1";
    candidate.similarity_permille = 1001U;
    assert(!dak_kavun_search_candidate_valid(&candidate));
    candidate.similarity_permille = 940U;
    {
        char oversized_title[DAK_KAVUN_SEARCH_MAX_TITLE + 2U];
        memset(oversized_title, 'x', sizeof(oversized_title));
        oversized_title[sizeof(oversized_title) - 1U] = '\0';
        candidate.title = oversized_title;
        assert(!dak_kavun_search_candidate_valid(&candidate));
    }
    assert(!dak_kavun_search_candidate_valid(NULL));
}

static void test_candidate_ranking_is_descending_and_stable(void)
{
    dak_kavun_search_candidate candidates[] = {
        { "p", "First", "https://img.example.test/a", "https://src.example.test/a", 800U },
        { "p", "Second", "https://img.example.test/b", "https://src.example.test/b", 950U },
        { "p", "Third", "https://img.example.test/c", "https://src.example.test/c", 950U },
        { "p", "Fourth", "https://img.example.test/d", "https://src.example.test/d", 400U }
    };

    assert(dak_kavun_search_sort_candidates(candidates, 4U));
    assert(candidates[0].similarity_permille == 950U);
    assert(candidates[1].similarity_permille == 950U);
    assert(candidates[0].title[0] == 'S');
    assert(candidates[1].title[0] == 'T');
    assert(candidates[2].similarity_permille == 800U);
    assert(candidates[3].similarity_permille == 400U);
}

static void test_invalid_candidate_array_is_not_partially_sorted(void)
{
    dak_kavun_search_candidate candidates[] = {
        { "p", "Lower", "https://img.example.test/a", "https://src.example.test/a", 200U },
        { "p", "Invalid", "http://img.example.test/b", "https://src.example.test/b", 1000U }
    };

    assert(!dak_kavun_search_sort_candidates(candidates, 2U));
    assert(candidates[0].similarity_permille == 200U);
    assert(candidates[1].similarity_permille == 1000U);
    assert(!dak_kavun_search_sort_candidates(NULL, DAK_KAVUN_SEARCH_MAX_CANDIDATES + 1U));
    assert(!dak_kavun_search_sort_candidates(NULL, 1U));
}

int main(void)
{
    test_search_requires_explicit_opt_in();
    test_text_mode_never_uploads_photo();
    test_reverse_image_uses_derived_preview_only();
    test_upload_waits_for_a_sanitized_preview();
    test_missing_description_disables_text_fallback();
    test_candidate_validation_rejects_untrusted_fields();
    test_candidate_ranking_is_descending_and_stable();
    test_invalid_candidate_array_is_not_partially_sorted();

    puts("Kavun Vision Search contracts passed.");
    return 0;
}
