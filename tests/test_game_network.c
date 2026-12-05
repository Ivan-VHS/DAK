#include "dak/game/network.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <string.h>

static void test_lockstep_waits_for_all_peers_and_sorts_inputs(void) {
    DakGameNetworkSession session;
    DakGameNetworkPeerSlot peers[4];
    DakGameNetworkInputSlot input_slots[16];
    DakGameNetworkPeerHandle peer_b;
    DakGameNetworkPeerHandle peer_a;
    DakGameNetworkInput outputs[4];
    DakGameNetworkInput untouched;
    const uint8_t payload_a[2] = {0xA1u, 0xA2u};
    const uint8_t payload_b[2] = {0xB1u, 0xB2u};
    size_t required = 0u;

    memset(&untouched, 0x5Au, sizeof(untouched));
    outputs[0] = untouched;
    assert(dak_game_network_init(&session, peers, 4u, input_slots, 16u, 4u) ==
           DAK_GAME_NETWORK_OK);
    assert(dak_game_network_peer_add(&session, 200u, &peer_b) == DAK_GAME_NETWORK_OK);
    assert(dak_game_network_peer_add(&session, 100u, &peer_a) == DAK_GAME_NETWORK_OK);
    assert(dak_game_network_receive_input(&session, peer_b, 3u, 1u,
                                          payload_b, 2u) == DAK_GAME_NETWORK_OK);

    assert(dak_game_network_collect_tick(&session, 3u, outputs, 4u, &required) ==
           DAK_GAME_NETWORK_NOT_READY);
    assert(required == 0u);
    assert(memcmp(&outputs[0], &untouched, sizeof(untouched)) == 0);

    assert(dak_game_network_receive_input(&session, peer_a, 3u, 1u,
                                          payload_a, 2u) == DAK_GAME_NETWORK_OK);
    assert(dak_game_network_collect_tick(&session, 3u, outputs, 1u, &required) ==
           DAK_GAME_NETWORK_BUFFER_TOO_SMALL);
    assert(required == 2u);
    assert(memcmp(&outputs[0], &untouched, sizeof(untouched)) == 0);

    assert(dak_game_network_collect_tick(&session, 3u, outputs, 4u, &required) ==
           DAK_GAME_NETWORK_OK);
    assert(required == 2u);
    assert(outputs[0].peer_id == 100u && outputs[0].payload[0] == 0xA1u);
    assert(outputs[1].peer_id == 200u && outputs[1].payload[0] == 0xB1u);
    assert(outputs[0].sequence == 1u && outputs[1].sequence == 1u);
    assert(dak_game_network_collect_tick(&session, 3u, outputs, 4u, &required) ==
           DAK_GAME_NETWORK_NOT_READY);
}

static void test_network_window_sequence_and_hotplug_lifecycle(void) {
    DakGameNetworkSession session;
    DakGameNetworkPeerSlot peers[2];
    DakGameNetworkInputSlot input_slots[8];
    DakGameNetworkPeerHandle peer;
    DakGameNetworkPeerHandle stale;
    const uint8_t payload = 0x11u;

    assert(dak_game_network_init(&session, peers, 2u, input_slots, 8u, 4u) ==
           DAK_GAME_NETWORK_OK);
    assert(dak_game_network_peer_add(&session, 55u, &peer) == DAK_GAME_NETWORK_OK);
    stale = peer;
    assert(dak_game_network_peer_add(&session, 55u, &peer) ==
           DAK_GAME_NETWORK_DUPLICATE_PEER);
    assert(dak_game_network_receive_input(&session, peer, 0u, 2u,
                                          &payload, 1u) == DAK_GAME_NETWORK_SEQUENCE_ERROR);
    assert(dak_game_network_receive_input(&session, peer, 4u, 1u,
                                          &payload, 1u) == DAK_GAME_NETWORK_WINDOW_EXCEEDED);
    assert(dak_game_network_receive_input(&session, peer, 1u, 1u,
                                          &payload, 1u) == DAK_GAME_NETWORK_OK);
    assert(dak_game_network_receive_input(&session, peer, 1u, 1u,
                                          &payload, 1u) == DAK_GAME_NETWORK_DUPLICATE_INPUT);
    assert(dak_game_network_receive_input(&session, peer, 0u, 2u,
                                          &payload, 1u) == DAK_GAME_NETWORK_TICK_REGRESSION);
    assert(dak_game_network_set_current_tick(&session, 10u) == DAK_GAME_NETWORK_OK);
    assert(dak_game_network_receive_input(&session, peer, 1u, 2u,
                                          &payload, 1u) == DAK_GAME_NETWORK_WINDOW_EXCEEDED);
    assert(dak_game_network_set_current_tick(&session, 9u) ==
           DAK_GAME_NETWORK_TICK_REGRESSION);
    assert(dak_game_network_peer_remove(&session, peer) == DAK_GAME_NETWORK_OK);
    assert(dak_game_network_peer_remove(&session, stale) == DAK_GAME_NETWORK_STALE_PEER);
    assert(dak_game_network_peer_add(&session, 66u, &peer) == DAK_GAME_NETWORK_OK);
    assert(peer.index == stale.index && peer.generation == stale.generation + 1u);
}

static void test_rollback_snapshot_restore_and_integrity(void) {
    DakGameRollbackStore store;
    DakGameRollbackFrame frames[4];
    uint8_t storage[4u * 16u];
    const uint8_t state[5] = {1u, 2u, 3u, 4u, 5u};
    uint8_t output[8];
    uint8_t untouched[8];
    size_t required = 0u;

    memset(output, 0xA5, sizeof(output));
    memcpy(untouched, output, sizeof(output));
    assert(dak_game_rollback_init(&store, frames, 4u, storage, sizeof(storage), 16u) ==
           DAK_GAME_NETWORK_OK);
    assert(dak_game_rollback_capture(&store, 7u, state, sizeof(state)) ==
           DAK_GAME_NETWORK_OK);
    assert(dak_game_rollback_restore(&store, 7u, output, 2u, &required) ==
           DAK_GAME_NETWORK_BUFFER_TOO_SMALL);
    assert(required == sizeof(state));
    assert(memcmp(output, untouched, sizeof(output)) == 0);
    assert(dak_game_rollback_restore(&store, 7u, output, sizeof(output), &required) ==
           DAK_GAME_NETWORK_OK);
    assert(required == sizeof(state));
    assert(memcmp(output, state, sizeof(state)) == 0);
    assert(dak_game_rollback_restore(&store, 3u, output, sizeof(output), &required) ==
           DAK_GAME_NETWORK_WINDOW_EXCEEDED);

    storage[(7u % 4u) * 16u] ^= 0xFFu;
    assert(dak_game_rollback_restore(&store, 7u, output, sizeof(output), &required) ==
           DAK_GAME_NETWORK_CHECKSUM_MISMATCH);
}

int main(void) {
    test_lockstep_waits_for_all_peers_and_sorts_inputs();
    test_network_window_sequence_and_hotplug_lifecycle();
    test_rollback_snapshot_restore_and_integrity();
    return 0;
}
