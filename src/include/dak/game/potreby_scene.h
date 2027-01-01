#ifndef DAK_GAME_POTREBY_SCENE_H
#define DAK_GAME_POTREBY_SCENE_H

#include "dak/game/potreby_combat.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PotrebySceneDamage {
    uint32_t damage_to_p1;
    uint32_t damage_to_p2;
    uint32_t blocked_to_p1;
    uint32_t blocked_to_p2;
} PotrebySceneDamage;

void potreby_scene_reset(PotrebyMatch *match, uint64_t seed);
void potreby_scene_step(
    PotrebyMatch *match,
    DakGameTransform *player1_transform,
    DakGameTransform *player2_transform,
    uint64_t tick_index,
    PotrebyStepReport *report,
    PotrebySceneDamage *damage_out
);

#ifdef __cplusplus
}
#endif
#endif
