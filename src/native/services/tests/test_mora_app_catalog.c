#include "mora_app_catalog.h"
#include <assert.h>
#include <stdio.h>

static void accepts_supported_route_families(void)
{
    assert(mora_app_catalog_validate_entry("kavun", "mora/app.js#kavun") == MORA_APP_CATALOG_OK);
    assert(mora_app_catalog_validate_entry("continuity", "ecosystem/mora/app.js#continuity") == MORA_APP_CATALOG_OK);
    assert(mora_app_catalog_validate_entry("dak-store", "desktop/system-apps.js#dak-store") == MORA_APP_CATALOG_OK);
}

static void rejects_unsafe_and_mismatched_routes(void)
{
    assert(mora_app_catalog_validate_entry("../store", "desktop/system-apps.js#store") == MORA_APP_CATALOG_INVALID_ID);
    assert(mora_app_catalog_validate_entry("dak-store", "../system-apps.js#dak-store") == MORA_APP_CATALOG_INVALID_PANEL);
    assert(mora_app_catalog_validate_entry("dak-store", "/desktop/system-apps.js#dak-store") == MORA_APP_CATALOG_INVALID_PANEL);
    assert(mora_app_catalog_validate_entry("dak-store", "desktop/system-apps.js#other") == MORA_APP_CATALOG_INVALID_PANEL);
    assert(mora_app_catalog_validate_entry("dak-store", "desktop/system-apps.js#dak-store/extra") == MORA_APP_CATALOG_INVALID_PANEL);
}

static void rejects_empty_and_null_values(void)
{
    assert(mora_app_catalog_validate_entry("", "mora/app.js#") == MORA_APP_CATALOG_INVALID_ID);
    assert(mora_app_catalog_validate_entry(NULL, "mora/app.js#kavun") == MORA_APP_CATALOG_INVALID_ID);
    assert(mora_app_catalog_validate_entry("kavun", NULL) == MORA_APP_CATALOG_INVALID_PANEL);
}

int main(void)
{
    accepts_supported_route_families();
    rejects_unsafe_and_mismatched_routes();
    rejects_empty_and_null_values();
    puts("Mora app-catalog contract: 3 groups passed");
    return 0;
}
