from __future__ import annotations

import copy
import hashlib
import json
import sys
import unittest
from pathlib import Path


BATTLE_SOURCE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BATTLE_SOURCE))
import battle_source_validation as validation  # noqa: E402


class DefinedMovePresentationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.documents, cls.raws, errors = validation.load_source_documents(
            BATTLE_SOURCE / "Initial"
        )
        if errors:
            raise AssertionError(errors)
        cls.provenance = json.loads(
            (BATTLE_SOURCE / "defined_move_presentation_provenance.json").read_text(
                encoding="utf-8"
            )
        )

    def validate(self, mutate):
        documents = copy.deepcopy(self.documents)
        mutate(documents)
        return validation.validate_documents(
            documents, self.raws,
            validation.DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES,
        )

    def test_exact_gap_retains_existing_rows_and_other_families(self):
        rows = self.documents["move_presentations"]
        new_rows = rows[92:]
        original_digest = hashlib.sha256(
            json.dumps(rows[:92], ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        ).hexdigest().upper()
        self.assertEqual("0B7D2D61C5E67CE85AB2040F3BB88C8FB82875F88908492D42FE2CF16061E40D", original_digest)
        current_bytes = self.raws["move_presentations"]
        marker = b'  },\n  {\n    "Name": "Move.SwordsDance"'
        self.assertEqual(1, current_bytes.count(marker))
        original_bytes = current_bytes.split(marker, 1)[0] + b"  }\n]\n"
        self.assertEqual(
            "97A3C86F84782F875DF0127387DC252D0E8B78EA57368D512C2AF994DDDF0056",
            hashlib.sha256(original_bytes).hexdigest().upper(),
        )
        self.assertEqual((144, 142, 50), (len(self.documents["moves"]), len(rows), len(new_rows)))
        self.assertEqual(set(validation.DEFINED_MOVE_PRESENTATIONS), {
            row["Name"].casefold() for row in new_rows
        })
        self.assertEqual(
            {"Move.FollowMe", "Move.HelpingHand"},
            {row["Name"] for row in self.documents["moves"]} - {row["Name"] for row in rows},
        )
        self.assertEqual(
            "816404F200745C856E3CC481A940F48254BD8393E0927B56B6749669342D2A0B",
            hashlib.sha256(self.raws["moves"]).hexdigest().upper(),
        )
        self.assertEqual(
            "42780CD36A035A909739C3E304C31F1B4C5CB369EC2CF9B6C5FB13F1362DFE56",
            hashlib.sha256(self.raws["move_learnsets"]).hexdigest().upper(),
        )
        self.assertEqual(
            "9EBC6B723307F8F5D4AE02F389B905E5518C024E376E3170371CF2B584C0A162",
            hashlib.sha256(self.raws["single_battle_move_exclusions"]).hexdigest().upper(),
        )

    def test_text_and_provenance_are_pinned(self):
        rows = {row["Name"]: row for row in self.documents["move_presentations"][92:]}
        entries = self.provenance["entries"]
        self.assertEqual(50, len(entries))
        self.assertEqual(set(rows), {entry["moveId"] for entry in entries})
        self.assertEqual(
            ["Move.FollowMe", "Move.HelpingHand"],
            self.provenance["deferredDoubleOnly"],
        )
        for entry in entries:
            with self.subTest(move=entry["moveId"]):
                row = rows[entry["moveId"]]
                self.assertEqual(entry["displayName"], row["DisplayName"])
                self.assertEqual(entry["descriptionSha256"],
                                 hashlib.sha256(row["ShortDescription"].encode("utf-8")).hexdigest().upper())
                if entry["textAuthority"] == "Project Pokemon USUM":
                    self.assertIn("/moves/usum/", entry["sourceUrl"])
                    self.assertEqual("2026-09-25", entry["retrievedOn"])
                else:
                    self.assertEqual(entry["exactDescription"], row["ShortDescription"])
                    self.assertTrue(entry["evidencePaths"])
        result = self.validate(lambda docs: None)
        self.assertTrue(result.is_valid, result.diagnostics)
        self.assertEqual(("move_presentations",), result.import_families)

    def test_bad_duplicate_and_missing_rows_fail_validation(self):
        for mutate, expected_code in (
            (lambda docs: docs["move_presentations"][92].__setitem__(
                "ShortDescription", "Wrong text."), "text.mismatch"),
            (lambda docs: docs["move_presentations"].append(
                copy.deepcopy(docs["move_presentations"][92])), "identity.duplicate"),
            (lambda docs: docs["move_presentations"].pop(), "count.mismatch"),
        ):
            with self.subTest(expected=expected_code):
                result = self.validate(mutate)
                self.assertFalse(result.is_valid)
                self.assertIn(expected_code, {d.code for d in result.diagnostics})


if __name__ == "__main__":
    unittest.main()
