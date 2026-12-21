#ifndef DAK_MORA_APP_CATALOG_H
#define DAK_MORA_APP_CATALOG_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum MoraAppCatalogStatus {
    MORA_APP_CATALOG_OK = 0,
    MORA_APP_CATALOG_INVALID_ID = 1,
    MORA_APP_CATALOG_INVALID_PANEL = 2
} MoraAppCatalogStatus;

/* Validate an application identifier and its same-id relative panel route. */
MoraAppCatalogStatus mora_app_catalog_validate_entry(const char *id, const char *panel);

#ifdef __cplusplus
}
#endif
#endif
