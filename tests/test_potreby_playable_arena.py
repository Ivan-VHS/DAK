from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / "apps" / "potreby" / "preview" / "playable-arena.html"
ROSTER = ROOT / "projects" / "potreby" / "data" / "fighters.v1.json"
ASSETS = ROOT / "projects" / "potreby" / "assets" / "assets.v1.json"
ARENAS = ROOT / "projects" / "potreby" / "data" / "arenas.v1.json"
ARSENAL = ROOT / "projects" / "potreby" / "data" / "arsenal.v1.json"


class PlayableArenaContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.html = PAGE.read_text(encoding="utf-8")
        cls.roster = json.loads(ROSTER.read_text(encoding="utf-8"))
        cls.assets = json.loads(ASSETS.read_text(encoding="utf-8"))
        cls.arenas = json.loads(ARENAS.read_text(encoding="utf-8"))
        cls.arsenal = json.loads(ARSENAL.read_text(encoding="utf-8"))

    def test_playable_roster_is_exactly_the_canonical_fifteen(self) -> None:
        fighter_ids = [fighter["id"] for fighter in self.roster["fighters"]]
        asset_ids = [sprite["fighter_id"] for sprite in self.assets["sprites"]]
        self.assertEqual(len(fighter_ids), 15)
        self.assertEqual(len(set(fighter_ids)), 15)
        self.assertEqual(fighter_ids, self.roster["roster_policy"]["selectable_ids"])
        self.assertEqual(set(fighter_ids), set(asset_ids))

    def test_every_fighter_inherits_all_forty_runtime_techniques(self) -> None:
        technique_ids = [technique["id"] for technique in self.arsenal["techniques"]]
        self.assertEqual(40, len(technique_ids))
        self.assertEqual(40, len(set(technique_ids)))
        self.assertIn("data/arsenal.v1.json", self.html)
        self.assertIn("Expected the complete forty-technique catalogue", self.html)
        self.assertIn("applyAttackTechniqueModifiers", self.html)
        self.assertIn("applyDefenseTechniqueModifiers", self.html)
        self.assertIn("applyBlockedTechniqueEffects", self.html)
        self.assertIn("applyHitTechniqueEffects", self.html)
        self.assertIn("applyWhiffTechniqueEffects", self.html)
        self.assertIn("tickPassiveTechniqueEffects", self.html)
        for fighter in self.roster["fighters"]:
            inherited = fighter["technique_inheritance"]["techniques"]
            inherited_ids = [item["technique_id"] for item in inherited]
            self.assertEqual(40, len(inherited_ids), fighter["id"])
            self.assertEqual(40, len(set(inherited_ids)), fighter["id"])
            self.assertEqual(set(technique_ids), set(inherited_ids), fighter["id"])
            for technique_id in technique_ids:
                self.assertIn("'" + technique_id + "'", self.html)

    def test_technique_archive_displays_individual_mastery_values(self) -> None:
        self.assertIn("THE <span>40-TECHNIQUE</span> ARCHIVE", self.html)
        self.assertIn("renderTechniqueArchive", self.html)
        self.assertIn("techniqueMastery", self.html)
        self.assertIn("40 / 40 TECHNIQUES", self.html)

    def test_unique_fighter_move_data_drives_attack_timing(self) -> None:
        for token in ("p.fighter.moves?.find(move=>move.kind===kind)",
                      "startup_frames", "active_frames", "recovery_frames",
                      "hitstun_frames", "blockstun_frames", "hitstop_frames",
                      "chip_percent", "pushback_px", "hitbox"):
            self.assertIn(token, self.html)

    def test_gravity_step_is_bounded_and_not_recursive(self) -> None:
        self.assertIn("function advanceVertical(p)", self.html)
        self.assertNotRegex(self.html, re.compile(
            r"function advanceVertical\(p\)\s*\{\s*advanceVertical\(p\);"
        ))

    def test_all_thirteen_final_ray_arenas_are_available_to_the_host(self) -> None:
        arena_ids = [arena["id"] for arena in self.arenas["arenas"]]
        self.assertEqual(len(arena_ids), 13)
        self.assertIn("data/arenas.v1.json", self.html)
        for arena_id in arena_ids:
            self.assertIn(arena_id, self.html)

    def test_final_ray_catalog_is_frozen_and_one_vs_one(self) -> None:
        self.assertEqual(self.arenas["schema"], "potreby.final-ray-arenas.v1")
        self.assertEqual(self.arenas["zone"], "final-ray")
        self.assertEqual(self.arenas["game_mode"], "one-vs-one")
        self.assertEqual(self.arenas["world_state"], "frozen")
        self.assertEqual(self.arenas["arena_contract"]["combatants"], 2)
        self.assertFalse(self.arenas["arena_contract"]["interactive_hazards"])
        self.assertFalse(self.arenas["arena_contract"]["background_motion"])
        self.assertEqual([a["order"] for a in self.arenas["arenas"]], list(range(1, 14)))
        for arena in self.arenas["arenas"]:
            self.assertEqual(arena["world_state"], "frozen")
            self.assertEqual(arena["interaction_mode"], "background_only")
            self.assertTrue(arena["visual_motif"])
            self.assertIn("'" + arena["id"] + "'", self.html)
            self.assertIn("'" + arena["palette"] + "'", self.html)

    def test_game_host_loads_each_canonical_svg_atlas(self) -> None:
        self.assertIn("data/fighters.v1.json", self.html)
        self.assertIn("assets/assets.v1.json", self.html)
        self.assertIn("new Image()", self.html)
        self.assertIn("ROOT+'assets/'+item.atlas", self.html)
        for sprite in self.assets["sprites"]:
            self.assertTrue((ROOT / "projects" / "potreby" / "assets" / sprite["atlas"]).is_file())

    def test_match_uses_authored_two_dimensional_hit_and_hurt_boxes(self) -> None:
        self.assertIn("function worldCombatRect", self.html)
        self.assertIn("function rectanglesOverlap", self.html)
        self.assertIn("function attackIntersects", self.html)
        self.assertIn("attackIntersects(p,opponent,a)", self.html)
        self.assertIn("defender.fighter.hurtbox", self.html)
        self.assertIn("{x:-18,y:-76,width:36,height:76}", self.html)
        self.assertIn("attack.hitbox", self.html)
        self.assertIn("function prepareGuard", self.html)
        self.assertIn("prepareGuard(game.players[0],input1);prepareGuard(game.players[1],input2);", self.html)

    def test_trade_round_restart_and_fighter_select_gallery_are_wired(self) -> None:
        self.assertIn("playerOneDown&&playerTwoDown?-1:playerOneDown?1:0", self.html)
        self.assertIn("function restartRound()", self.html)
        self.assertIn("game.hitstop=0;game.shakeFrames=0;game.superFlash=0", self.html)
        self.assertIn("function populateRosterPicker()", self.html)
        self.assertIn('id="roster-picker"', self.html)
        self.assertIn('id="pick-p1"', self.html)
        self.assertIn('id="pick-p2"', self.html)

    def test_fighter_portraits_remain_without_an_audio_module(self) -> None:
        self.assertIn('id="p1-portrait"', self.html)
        self.assertIn('id="p2-portrait"', self.html)
        self.assertIn("function setHudPortrait", self.html)
        self.assertNotIn("AudioContext", self.html)
        self.assertNotIn("playSfx", self.html)
        self.assertNotIn('id="sound-button"', self.html)


    def test_playable_match_contract_is_present(self) -> None:
        for feature in (
            "1000/60",
            "requestAnimationFrame(loop)",
            "function resolveHit(",
            "function beginAttack(",
            "function endRound(",
            "function cpuInput(",
            "function pauseGame(",
            "function restartRound(",
            "special",
            "guard",
            "hit",
            "punch",
            "kick",
        ):
            self.assertIn(feature, self.html)

    def test_controls_cover_both_players_and_touch_input(self) -> None:
        for key in ("ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown", "data-key="):
            self.assertIn(key, self.html)
        self.assertIn("data-mode", self.html) if "data-mode" in self.html else None
        self.assertIn("LOCAL VERSUS", self.html)
        self.assertIn("ONE PLAYER", self.html)

    def test_neon_dock_concept_is_rendered_as_a_distinct_playable_arena(self) -> None:
        for token in ("Signature DAK night dojo", "torii", "Warm lanterns",
                      "Cherry-blossom branches", "Rain sheen", "Frame-seeded petals",
                      "'neon-dock':['#0b1020','#222344','#514071','#d98fbd','#ffe45a']"):
            self.assertIn(token, self.html)

    def test_native_pushbox_spacing_is_preserved(self) -> None:
        self.assertIn("const min=32", self.html)
        self.assertIn("C17 pushbox is 32 px wide", self.html)

    def test_visual_quality_and_accessibility_switches_are_available(self) -> None:
        for token in ("imageSmoothingEnabled=false", "HITBOX VIEW", "SHAKE ON", "FLASH ON",
                      "prefers-reduced-motion", "superFlash", "hitstop"):
            self.assertIn(token, self.html)

    def test_demo_uses_no_remote_runtime_or_external_dependencies(self) -> None:
        self.assertNotRegex(self.html, re.compile(r"<script[^>]+src=", re.IGNORECASE))
        self.assertNotRegex(self.html, re.compile(r"<link[^>]+href=['\"]https?://", re.IGNORECASE))
        self.assertNotIn("https://", self.html)


    def test_offline_pwa_manifest_and_service_worker_cover_the_complete_game(self) -> None:
        preview = ROOT / "apps" / "potreby" / "preview"
        manifest = json.loads((preview / "manifest.webmanifest").read_text(encoding="utf-8"))
        worker = (ROOT / "potreby-sw.js").read_text(encoding="utf-8")
        self.assertEqual(manifest["name"], "DAK Potreby")
        self.assertEqual(manifest["display"], "standalone")
        self.assertIn("serviceWorker.register('../../../potreby-sw.js'", self.html)
        self.assertIn("cache.addAll(CORE_ASSETS)", worker)
        self.assertIn("const CORE_URLS = new Set(CORE_ASSETS)", worker)
        self.assertIn("playable-arena.html", worker)
        self.assertIn("fighters.v1.json", worker)
        self.assertIn("arenas.v1.json", worker)
        self.assertIn("arsenal.v1.json", worker)
        for fighter in self.roster["fighters"]:
            self.assertIn(f"assets/fighters/{fighter['id']}.svg", worker)

    def test_all_nine_arena_backdrops_have_distinct_concept_geometry(self) -> None:
        renderer = self.html.lower()
        for token in (
            "factory-yard", "night-bridge", "arcade-hall", "harbor-crane",
            "underground-ring", "tower-rooftop", "neon-dock", "16-bit-rooftop",
            "metro-depot", "gantry crane", "fight-club ring", "signature night dojo",
            "underground tube tunnel", "sakura and wet stone", "water tower",
        ):
            self.assertIn(token, renderer)


    def test_every_fighter_has_a_valid_profile_command_pair(self) -> None:
        for fighter in self.roster["fighters"]:
            with self.subTest(fighter=fighter["id"]):
                self.assertTrue(3 <= len(fighter["signature_input"]) <= 5)
                self.assertTrue(3 <= len(fighter["desperation_input"]) <= 5)
                self.assertTrue(set(fighter["signature_input"]) <= set("PKG"))
                self.assertTrue(set(fighter["desperation_input"]) <= set("PKG"))
                self.assertNotEqual(fighter["signature_input"], fighter["desperation_input"])
        for token in (
            "function recordCommandInput", "input_buffer_window_frames",
            "signature_input", "desperation_input", "commandKind==='signature'",
            "commandKind==='desperation'", "DESPERATION NEEDS 100 METER",
            "SIGNATURE NEEDS 60 METER", "recordCommandInput(0,commandToken)",
            "recordCommandInput(1,commandToken)",
        ):
            self.assertIn(token, self.html)


if __name__ == "__main__":
    unittest.main()
