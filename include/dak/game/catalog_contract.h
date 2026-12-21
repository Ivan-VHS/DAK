#ifndef DAK_GAME_CATALOG_CONTRACT_H
#define DAK_GAME_CATALOG_CONTRACT_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Validate the deliberately non-launchable v1 catalogue boundary.
 * IDs are lowercase slugs; statuses are one of the three reviewed v1 states.
 * Returns 1 for a valid row and 0 otherwise.
 */
int dak_game_catalog_entry_contract_valid(
    const char *game_id,
    const char *status,
    int launchable);

#ifdef __cplusplus
}
#endif

#endif
