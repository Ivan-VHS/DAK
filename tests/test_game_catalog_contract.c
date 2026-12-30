#include "dak/game/catalog_contract.h"

#include <stdio.h>

int main(void)
{
    if (!dak_game_catalog_entry_contract_valid("potreby", "in_review", 0)) {
        fputs("valid review entry was rejected\n", stderr);
        return 1;
    }
    if (!dak_game_catalog_entry_contract_valid("aether-relay", "in_review", 0)) {
        fputs("valid Aether Relay entry was rejected\n", stderr);
        return 2;
    }
    if (!dak_game_catalog_entry_contract_valid("rift-warden", "in_review", 0)) {
        fputs("valid Rift Warden entry was rejected\n", stderr);
        return 3;
    }
    if (dak_game_catalog_entry_contract_valid("../escape", "planned", 0)) {
        fputs("path-like game id was accepted\n", stderr);
        return 4;
    }
    if (dak_game_catalog_entry_contract_valid("bad--id", "planned", 0)) {
        fputs("malformed game id was accepted\n", stderr);
        return 5;
    }
    if (dak_game_catalog_entry_contract_valid("potreby", "unknown", 0)) {
        fputs("unknown maturity state was accepted\n", stderr);
        return 6;
    }
    if (dak_game_catalog_entry_contract_valid("potreby", "in_review", 1)) {
        fputs("unverified game was marked launchable\n", stderr);
        return 7;
    }

    puts("DAK fused game catalogue C contract passed.");
    return 0;
}
