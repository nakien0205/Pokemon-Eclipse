"""Sound and Punch move flags read by Soundproof and Iron Fist (Ability Batch 8)."""

from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402

# Gen VII lists; moves the catalog does not define yet are skipped.
SOUND_MOVES = """Growl Roar Sing Supersonic Screech Snore Uproar MetalSound GrassWhistle HyperVoice PerishSong
HealBell BugBuzz Chatter Round EchoedVoice RelicSong Snarl NobleRoar DisarmingVoice PartingShot Boomburst Confide
SparklingAria ClangingScales""".split()
PUNCH_MOVES = """CometPunch MegaPunch FirePunch IcePunch ThunderPunch DizzyPunch MachPunch DynamicPunch FocusPunch
MeteorMash ShadowPunch SkyUppercut HammerArm BulletPunch DrainPunch PowerUpPunch IceHammer PlasmaFists""".split()


class DexPart2MoveFlagTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.documents, cls.raw, diagnostics = validation.load_source_documents(
            BATTLE_SOURCE / "Initial")
        if diagnostics:
            raise AssertionError(diagnostics)

    def codes(self, name, flag):
        documents = copy.deepcopy(self.documents)
        next(row for row in documents["moves"] if row["Name"] == name)["Flags"].append(flag)
        result = validation.validate_documents(
            documents, dict(self.raw), validation.DEX_PART2_FOCUS_ENERGY_IMPORT_FAMILIES)
        return {(item.family, item.code) for item in result.diagnostics}

    def test_flags_match_the_gen_vii_lists(self):
        for flag, expected in (("Sound", SOUND_MOVES), ("Punch", PUNCH_MOVES)):
            for row in self.documents["moves"]:
                self.assertEqual(row["Name"].removeprefix("Move.") in expected, flag in row["Flags"],
                                 f"{row['Name']} {flag}")

    def test_sound_needs_bypasses_substitute(self):
        self.assertIn(("moves", "effect.incompatible"), self.codes("Move.Tackle", "Sound"))

    def test_punch_needs_a_damaging_move(self):
        self.assertIn(("moves", "effect.incompatible"), self.codes("Move.Harden", "Punch"))


if __name__ == "__main__":
    unittest.main()
