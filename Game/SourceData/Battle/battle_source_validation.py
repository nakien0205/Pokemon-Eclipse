"""Pure, deterministic validation for the canonical Battle source bundle.

This module deliberately has no Unreal dependency.  The importer and host-side
tests both use the same validation entry point before any package is loaded.
"""

from __future__ import annotations

import argparse
import copy
import hashlib
import json
import re
from dataclasses import asdict, dataclass
from pathlib import Path
from types import MappingProxyType
from typing import Any, Mapping, Sequence


SOURCE_FILES = MappingProxyType(
    {
        "species_forms": "species_forms.json",
        "natures": "natures.json",
        "moves": "moves.json",
        "abilities": "abilities.json",
        "items": "items.json",
        "conditions": "conditions.json",
        "type_chart": "type_chart.json",
        "display_names": "display_names.json",
        "move_presentations": "move_presentations.json",
        "item_presentations": "item_presentations.json",
        "runtime_scenario": "runtime_scenario.json",
        "move_learnsets": "move_learnsets.json",
        "single_battle_move_exclusions": "single_battle_move_exclusions.json",
    }
)
MUTABLE_FAMILIES = (
    "species_forms",
    "natures",
    "moves",
    "abilities",
    "items",
    "conditions",
    "display_names",
)
STEP1_IMPORT_FAMILIES = ("move_presentations", "runtime_scenario")
STEP3_IMPORT_FAMILIES = ("item_presentations", "runtime_scenario")
STEP4_IMPORT_FAMILIES = (
    "species_forms",
    "abilities",
    "display_names",
    "runtime_scenario",
)
IMPORTABLE_FAMILIES = MUTABLE_FAMILIES + ("move_presentations", "item_presentations", "runtime_scenario", "move_learnsets", "single_battle_move_exclusions")
STEP5_IMPORT_FAMILIES = (
    "species_forms", "moves", "display_names", "move_presentations", "runtime_scenario",
)
DEX_PART2_DAMAGE_IMPORT_FAMILIES = ("moves", "move_presentations")
DEX_PART2_STAT_STAGES_IMPORT_FAMILIES = ("moves", "move_presentations", "single_battle_move_exclusions")
DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES = ("moves", "move_presentations")
DEX_PART2_ALWAYS_HIT_PRIORITY_IMPORT_FAMILIES = ("moves", "move_presentations")
DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES = ("moves", "move_presentations")
DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES = ("moves", "move_presentations", "conditions")
DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES = ("moves", "move_presentations")
DEX_PART2_SELF_HEAL_IMPORT_FAMILIES = ("moves", "move_presentations")
DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES = ("move_presentations",)
DEX_PART1_IMPORT_FAMILIES = ("species_forms", "abilities", "display_names")
DEBUG_LEARNSETS_IMPORT_FAMILIES = ("move_learnsets",)
VALIDATE_ONLY_FAMILIES = ("type_chart",)
APPROVED_IMPORT_PROFILES = (
    MUTABLE_FAMILIES,
    STEP1_IMPORT_FAMILIES,
    STEP3_IMPORT_FAMILIES,
    STEP4_IMPORT_FAMILIES,
    STEP5_IMPORT_FAMILIES,
    DEX_PART2_DAMAGE_IMPORT_FAMILIES,
    DEX_PART2_STAT_STAGES_IMPORT_FAMILIES,
    DEX_PART2_MAJOR_STATUS_SECONDARY_IMPORT_FAMILIES,
    DEX_PART2_ALWAYS_HIT_PRIORITY_IMPORT_FAMILIES,
    DEX_PART2_SINGLE_STAT_STAGES_IMPORT_FAMILIES,
    DEX_PART2_MINIMIZE_PARALYSIS_IMPORT_FAMILIES,
    DEX_PART2_EVASION_SPREAD_STAT_STAGES_IMPORT_FAMILIES,
    DEX_PART2_SELF_HEAL_IMPORT_FAMILIES,
    DEFINED_MOVE_PRESENTATIONS_IMPORT_FAMILIES,
    DEX_PART1_IMPORT_FAMILIES,
    DEBUG_LEARNSETS_IMPORT_FAMILIES,
)
EXPECTED_COUNTS = MappingProxyType(
    {
        "species_forms": 153,
        "natures": 25,
        "moves": 144,
        "abilities": 79,
        "items": 14,
        "conditions": 41,
        "type_chart": 18,
        "display_names": 153,
        "move_presentations": 142,
        "item_presentations": 3,
        "runtime_scenario": 1,
        "move_learnsets": 153,
        "single_battle_move_exclusions": 1,
    }
)
ACCEPTED_C10A_HASHES = MappingProxyType(
    {
        "species_forms": "74A8C58DE106511748055F66C6E3E7D8FB881B04EBF844B2F7528817B08FC9DC",
        "natures": "92DEC15A9727809B496F0DA932052AA5F4AE5704D9954F9A49681257871BB319",
        "moves": "4AA41851A6F031155E492A60157EF60ECA29C742A388C87230F154B5D42B2299",
        "abilities": "5319A7F4BDEA20E5DFBE61544A57927D1C83D29D8893EDC65776F43BA9EACD6F",
        "items": "78980395765FB8A465BDEA600B92A394C381433A38598E233C1EB395B760E378",
        "conditions": "2119768D8A4D43762DD90D7872EFA5AED4558DACD3B5611ECD69C9E28BD3AB27",
    }
)
ACCEPTED_STEP1_HASHES = MappingProxyType(
    {
        "move_presentations": "FFE11C0C53A8894E9977BAD73212EB6B8497F0E5EBF2C0C2A73EE5B75F412AC7",
        "runtime_scenario": "904367D8D2A691624EF8F1A737AB97EB9BBBD4DE46565B13E39A8CB5A39DEC18",
    }
)
ACCEPTED_STEP3_HASHES = MappingProxyType(
    {
        "item_presentations": "E153635C0BF7D1B7490A198C4C7849B3059DE9DE06F28C9B580E292FBBFA9BA4",
        "runtime_scenario": "82CDD97BEF17D3445DFAE6BD02F0C2CC335BC250D66E29C74B264EF0EC4F74EC",
    }
)
ACCEPTED_STEP4_HASHES = MappingProxyType(
    {
        "species_forms": "0992ED4F01BAF54EC45C58EA55E93A2BA0E7D96BCC56FABE11C2655F4C744155",
        "abilities": "8EE6C1B5C2E1179028F17529B53242135F58602C55E3AF4147D340CC62D1DD3E",
        "display_names": "8164FABF1A2D9CE596885BE6E90B0D3F3907138BB0790EE8D051B186663AFD5F",
        "runtime_scenario": "79D058A27A6FA308BE608AD5B20F3073341EFBDF6BAD90AAF084825DCA914B36",
    }
)
ACCEPTED_STEP5_HASHES = MappingProxyType(
    {
        "moves": "028E6000E64CF6178D58543AFFC5E95CB76D46BC6E982C51C8F8D10F4AA358B0",
        "move_presentations": "DF327761B66B0785F6B0C3AA3CF9C9D6A614D7E4A68085D0F4F03338DC035746",
        "runtime_scenario": "B422C663F663AFB56BC37DD3B89EA605BF3B4D10A89A69F1E9BBAD4E17AB20E4",
        "move_learnsets": "696F2F4895B33046211C41C9F7716D89D079F0CF7C039DC8F6242B64E35640EB",
    }
)
ACCEPTED_STEP8_HASHES = MappingProxyType(
    {
        "item_presentations": "67035EF4C909D643ABD45AE3F99439E85D853854878F2FA9CED6F43BD257284D",
        "runtime_scenario": "94365EFB81591448B3690E072857D0E52BEA037FE9E53279B075138A1E7D3A70",
    }
)
ACCEPTED_DEX_PART1_HASHES = MappingProxyType(
    {
        "species_forms": "FB6ED3EBE694A187F9E9891900651972DC56A9E7A17135325610B01BFC30884F",
        "abilities": "4FA501009ACF964260F5AEC119080187A6C6CF49F1C6F519A811D29B6F80E66A",
        "display_names": "193E9CCC406683911534B05DF79F2F28949E3BFCBC35F1A509C34F567131BFF1",
        "move_learnsets": "42780CD36A035A909739C3E304C31F1B4C5CB369EC2CF9B6C5FB13F1362DFE56",
    }
)
ACCEPTED_DEX_PART2_DAMAGE_HASHES = MappingProxyType(
    {
        "moves": "98B1680C5D2547D3FBF8985E00197663E97EC518D6E037D83E301C2FBB3E7D08",
        "move_presentations": "DD2BE65D1AE4221A06DBAB541E8DC504982869FD59CF8CC05E4EDFD70F9D7236",
    }
)
ACCEPTED_DEX_PART2_STAT_STAGES_HASHES = MappingProxyType(
    {
        "moves": "FC72297B62D332D164D962A8DC2DFA91D6CD1123AA3DC7952F9CDCFC8EF31B4C",
        "move_presentations": "CEC92841C4785121984D26722CED1BD3AFDD332F6B2974BD04D4F523221D8D3F",
        "single_battle_move_exclusions": "9EBC6B723307F8F5D4AE02F389B905E5518C024E376E3170371CF2B584C0A162",
    }
)
ACCEPTED_DEX_PART2_MAJOR_STATUS_SECONDARY_HASHES = MappingProxyType(
    {
        "moves": "80FF7E7D6021DFC1095F18CDE05C6BF38CEC73D571372E299BC1CC698297E6C0",
        "move_presentations": "EA5CE95FD305F91FB980D1A52F1397DE4C79ED1719A27175E9AC35BD7F5DDD1C",
    }
)
ACCEPTED_DEX_PART2_ALWAYS_HIT_PRIORITY_HASHES = MappingProxyType(
    {
        "moves": "75FC83B35C0F36DAACC36506F67CF16B6644B5EEDFC7F98536FE763BFA4B3F1B",
        "move_presentations": "D175C76103FD8A3F11A1C367F0F9E9DCAB8D5A542AFE0E7882A0F71D6A2C1B81",
    }
)
ACCEPTED_DEX_PART2_SINGLE_STAT_STAGES_HASHES = MappingProxyType(
    {
        "moves": "D5F55FD82C61296C4858B1595CC31314023F43F78871A4BBEB85F96A5902FAEB",
        "move_presentations": "DCEF16CD973A4D66BDA2302C1C5C5A0D89A6A84D936FA2AD74FAC4C3F6B8578F",
    }
)
ACCEPTED_DEX_PART2_MINIMIZE_PARALYSIS_HASHES = MappingProxyType(
    {
        "moves": "7564B6A859B47D8C0E47F0164E0592D22F7FCC807C24BFE84E0400062D3A26FD",
        "move_presentations": "1B8B946D6F7DC11B4F61199A8B7380C0AD68CB80F7B7E1211AFE1B9A44B013F3",
        "conditions": "F08F27D176E333D5E40A7C81199233647C8213D7AC8921FA27802D3A667A934D",
    }
)
ACCEPTED_DEX_PART2_EVASION_SPREAD_STAT_STAGES_HASHES = MappingProxyType(
    {
        "moves": "D3AE1E2E531E194B501249B4DC7C53D2BA214B02BECE1F9C5E3899EF7B251A53",
        "move_presentations": "DD570C4923EE5789B815EA317A7C02DAEB6F9A77FE72827CFB837318BDD085BF",
    }
)
ACCEPTED_DEX_PART2_SELF_HEAL_HASHES = MappingProxyType(
    {
        "moves": "816404F200745C856E3CC481A940F48254BD8393E0927B56B6749669342D2A0B",
        "move_presentations": "97A3C86F84782F875DF0127387DC252D0E8B78EA57368D512C2AF994DDDF0056",
    }
)
ACCEPTED_DEFINED_MOVE_PRESENTATIONS_HASHES = MappingProxyType(
    {"move_presentations": "A6F49F402A13A070529C68DC65C658F41635A6ACBDCA9059254FD479C420A6C1"}
)

DEFINED_MOVE_PRESENTATIONS = MappingProxyType(
    {
        "move.swordsdance": ("Swords Dance", "30cc21299019f2509519e838878e7dc590acc35ecce2ac47911afe9bf2322964"),
        "move.thunderwave": ("Thunder Wave", "5566e3ca510d54c4491525fea26bae2733badc5f8b0c421bce1ad22f3cdd4116"),
        "move.willowisp": ("Will-O-Wisp", "417931a3d12ca283cbd325495956444852384b8e37bd2941d3d082175d67b89d"),
        "move.icebeam": ("Ice Beam", "e8ea7c6607e1ea90153fc23d44f00ea4c99aae3960f6a65053a75758c32823cd"),
        "move.toxic": ("Toxic", "b8493da53e396c75c718e1b13d06e60d645bc5db833fbf4f59229c91e211f752"),
        "move.protect": ("Protect", "2963f6926f4306dec94101d351607bb60071aafe817e959648d3a1ea5d2e8657"),
        "move.leechseed": ("Leech Seed", "5685ec1501fdd44605e8d4b72244a2dadedd991c70133728c11def80ce0228ac"),
        "move.wrap": ("Wrap", "e5c4e5b5f52062260bb18756925c2fd7189d1fe9c5dfe7366cec1ddaca93508d"),
        "move.meanlook": ("Mean Look", "15c9d6a6268e984cee89a0d19c8e3bae0a4c5ea6850d19d6e0cf503ba55db9d3"),
        "move.taunt": ("Taunt", "5d944000e159b91575a0d3d807fae9ceffc01dde066729460c2c665cd39101be"),
        "move.encore": ("Encore", "0dd1a5ebebdf67016c7e18ce91f06295179469767708c3c57f0f14856e2dceb1"),
        "move.disable": ("Disable", "3e2020c85fa6a08d9d3188d14b5de5866d3adf1b606c9e4fc45f4dc5ab5f7028"),
        "move.substitute": ("Substitute", "6a6704bf136a717b1a4945afa488b8713ce95fb327d5600a0367d28c9bf72409"),
        "move.solarbeam": ("Solar Beam", "4944f4d4a29f23e1ca21a15a2e0709f53aee309b6903a5d53826434713a03faf"),
        "move.hyperbeam": ("Hyper Beam", "4c33c8a5a4f122655005dee1c3b09f173db067f343b3a71a708c97654259052c"),
        "move.fly": ("Fly", "59e9c3b758110f9677114a68f560de45c1fec4805ebbaa3d0748c87e223088d1"),
        "move.thunder": ("Thunder", "45fdcfd7de55870b61ac04729330061ff129d605b457fd3e527bbe7229a20e28"),
        "move.bulletseed": ("Bullet Seed", "44eb6fe2853d9aa1ee627048af09f0f8bc7b9f9763da26e7ff39310f008246e6"),
        "move.gigadrain": ("Giga Drain", "09ec3f7b6a0a9d7a2d58fde851406b3673dd7a5f97709cb1c5b9e04706f32a16"),
        "move.recover": ("Recover", "2e0d81ffce30470a7f638847d4426b8052c02b6102fb89fd1fbfcaeab41cea01"),
        "move.uturn": ("U-turn", "e444f6cc27103e968c0cb7ff50948382e9ebe854161f2e3fee7dd2a1081451a8"),
        "move.roar": ("Roar", "e253dfa4043dbc2d762ac8efdef0bd069585165c0b9cd4b6e306385d26d2cfd6"),
        "move.knockoff": ("Knock Off", "d94240532c71a58ae5949414786c35c689e99bea94241ec6b4710c70cfe1d3b2"),
        "move.trick": ("Trick", "4b10cfe2a528101a46cb58481ffa1273ddd935bc8601f183f1d35658873d8977"),
        "move.thief": ("Thief", "bdb84b5e7ae1cf93f99502613ef6e6219fc41233f04edd44431a6a24a36f074a"),
        "move.recycle": ("Recycle", "539a72dd825f805b8c5b2cf18eb4563fbcfc4e3ea212cc6b6a485babaaafe262"),
        "move.rapidspin": ("Rapid Spin", "c79f7d4d94f08546b876034c0ab824bf208d1b077f3f8d327463c0b74cc6959c"),
        "move.defog": ("Defog", "a8a3fe45b8eabdf6ae9cd93b67348d14fcc628e4b01a16c3822270759ee29133"),
        "move.brickbreak": ("Brick Break", "c09f67624bf0e5d3742c784314f05b4b257b56810de7ba54c0212f2fca8a151e"),
        "move.sunnyday": ("Sunny Day", "ad2bfe7bcd8a8aab5e6222c57e1aa2c35b517ca44c8be458c0cbb2bb3e9a9ee3"),
        "move.raindance": ("Rain Dance", "8e1d549d9d96f4300f979894ee381064d5f3e73fb951aff132ce1ad8b032d032"),
        "move.sandstorm": ("Sandstorm", "990295a122ec88618cf7288b5b1fc3cb7b4e83816b5cc0242355ec5c7d4122eb"),
        "move.snowscape": ("Snowscape", "8b6c5bd091c623f93e0685368b91484e8222c0dcc27c4001305559556282d26a"),
        "move.electricterrain": ("Electric Terrain", "8d60a8455c443aefb3f33d304f2ebf0eb7d97827048f04aa1de370ffbe158149"),
        "move.grassyterrain": ("Grassy Terrain", "857cb3286ecbf9624ae7d40e7f71e3a132673be15843a4de334bc9dc428ca82f"),
        "move.mistyterrain": ("Misty Terrain", "0349c0c867cc98cf807cec74c4a11dae9df81bd125983e0062e0d8eeb17ffd37"),
        "move.psychicterrain": ("Psychic Terrain", "c33186ac12bcd7f65b41da8cb64ab7d7339e860e8aeb2ccfb3a62aa2c3b73e88"),
        "move.spikes": ("Spikes", "3d719e258871da8c90f16240e4b960b849e11f935ef8d7f67fca5f26ec083848"),
        "move.toxicspikes": ("Toxic Spikes", "df9a0bcdc2d41ab3a12a79cee27ba0f918ae9da08a408970f58c76b31af66132"),
        "move.stealthrock": ("Stealth Rock", "f96ef32332170e33cf1671b9ea70c4af492d1b455a8de413b3fae602d83b3930"),
        "move.stickyweb": ("Sticky Web", "f112809ac6058281beb5b5adc9a285abd40096c3132382b9f40aeaf2a5e9ce9e"),
        "move.reflect": ("Reflect", "349fca9fd489323a275d1595ff5f8c6d6dac194dedccef76da6e39582f2c0725"),
        "move.lightscreen": ("Light Screen", "d144520d97cfa417777eeea771757fcd283cecee76bd4e124aab3c552ef96418"),
        "move.auroraveil": ("Aurora Veil", "40781ebc8fa90e19a96b31ccfcde0d92fc0a6137ea94839d8f4f07cabd1311e9"),
        "move.trickroom": ("Trick Room", "00abe901c519b30a2f741cfff95f00c8606170d52bceeb23266f1473354e6174"),
        "move.magicroom": ("Magic Room", "62b5f39c1f589c355e35c13fa26633116a6e1ecbe1785b6e6582af04c285aa22"),
        "move.wonderroom": ("Wonder Room", "d5193d0db89bb5dcfd6bf154d9af9e04860f6b41d1035c49d3933aefc638b2ed"),
        "move.tailwind": ("Tailwind", "984fc689572d8b55ca9cc501fdaf1c63797a4ccc85cc13f317b10fd20a219cb7"),
        "move.safeguard": ("Safeguard", "09b5da7b2473952201a0fd3280b9eee29cb12546d1cde8d8b79fc09540f146f5"),
        "move.mist": ("Mist", "090f90dde78a9aec33bff66ae0c0967382db4785c2064f1a204e3d0928110974"),
    }
)
ACCEPTED_SOURCE_HASHES = MappingProxyType(
    {
        **ACCEPTED_C10A_HASHES,
        **ACCEPTED_STEP1_HASHES,
        **ACCEPTED_STEP3_HASHES,
        **ACCEPTED_STEP4_HASHES,
        **ACCEPTED_STEP5_HASHES,
        **ACCEPTED_STEP8_HASHES,
        **ACCEPTED_DEX_PART1_HASHES,
        **ACCEPTED_DEX_PART2_DAMAGE_HASHES,
        **ACCEPTED_DEX_PART2_STAT_STAGES_HASHES,
        **ACCEPTED_DEX_PART2_MAJOR_STATUS_SECONDARY_HASHES,
        **ACCEPTED_DEX_PART2_ALWAYS_HIT_PRIORITY_HASHES,
        **ACCEPTED_DEX_PART2_SINGLE_STAT_STAGES_HASHES,
        **ACCEPTED_DEX_PART2_MINIMIZE_PARALYSIS_HASHES,
        **ACCEPTED_DEX_PART2_EVASION_SPREAD_STAT_STAGES_HASHES,
        **ACCEPTED_DEX_PART2_SELF_HEAL_HASHES,
        **ACCEPTED_DEFINED_MOVE_PRESENTATIONS_HASHES,
    }
)
ACCEPTED_PINNED_MANIFEST_SHA256 = (
    "721EE44EF5D0EF6B9522D4BA1A94546D7032D1F17E1CAE812D52C4EC8D986629"
)

# USUM page text pins for the first Part 2 ordinary-damage batch.
DEX_PART2_DAMAGE_PRESENTATIONS = MappingProxyType(
    {
        "move.dragonpulse": ("Dragon Pulse", "dc1a44e6acd281622be212495ea630fea0e7a0234af1ea19798eb7f52a38ddc9"),
        "move.drillpeck": ("Drill Peck", "13bc352fe649120ca5e8db0875ec960c73358c4a2d3176b28d10d72506762044"),
        "move.eggbomb": ("Egg Bomb", "c2ca38ebd414282b8d71512f5033ab68ca05f6bb7be9dd9a753658b328b479d1"),
        "move.highhorsepower": ("High Horsepower", "73fcc0b2b93f536658201c0974828a817c58cba7b07e659b475f6e462193adaf"),
        "move.hornattack": ("Horn Attack", "dd224a9e7ddf4e2be2b109d16af0e28b89320e8eb8f6cfe6bad460c97d691916"),
        "move.hydropump": ("Hydro Pump", "d683f356118d65f67acca5a258dca5d693af4a63137aa6a96797de414e1e7a5f"),
        "move.megakick": ("Mega Kick", "e93076db8703bc1f1790bfba5b4b20245c0aec3b76da7bafa76b78c9a7b6fc5c"),
        "move.megapunch": ("Mega Punch", "95bbd600247b3080324bdbfc0f28bab05ad415389be9e5237a852d9d66ecc070"),
        "move.megahorn": ("Megahorn", "4d7f082cd3fc0b8d006da43a757a4156d1d662b66205d0dd7425e116a74d3718"),
        "move.peck": ("Peck", "8b2ef1c47c396cf462157813b0cc74528b1ddf614a13a7624d8b5023393abffc"),
        "move.pound": ("Pound", "b3de9636fab8f95cb6e8c4affa8579be9e9700566a2240b81eaf9d52988cd5fb"),
        "move.powergem": ("Power Gem", "130a6f73e47dbc0875f72dc5790c544b6e9605c02a9ff86eaaae6edfd40b21df"),
        "move.powerwhip": ("Power Whip", "83fb2212215ccf893694ca02e612b4b8b187a357840bcf472b14e7af8eb981b7"),
        "move.rockthrow": ("Rock Throw", "52b3e145bfe37a6dc32c2114db22275f7ff48fbd8611bc342ae3ffb420622039"),
        "move.seedbomb": ("Seed Bomb", "d6ceb77cde93fb147ea26fa7dbd7608212ca21be25aea527a756cdd16f59bcc0"),
        "move.slam": ("Slam", "33821c44e912ad856bf9b31faf35bc3157e75fe5ee445833213c754b5c7351e6"),
        "move.strength": ("Strength", "6c45d59c2f3594023ab8803838dd779412bf337e611137ae9e14bbf5a200f17d"),
        "move.vicegrip": ("Vice Grip", "e64210c6421bce4c58dafdaff4faefc7c39ddbaea379e3783d2a4a88a5ea0633"),
        "move.wingattack": ("Wing Attack", "f81741fa72f24bc4c35cfd0d375ad9166d8a54dc51cbafb988896e41bf82d4c2"),
        "move.xscissor": ("X-Scissor", "e290499cfab73ff37295e2ff04496252e0201fbf26e3b187e30cae6bdae13232"),
    }
)
DEX_PART2_STAT_STAGES = MappingProxyType({
    "move.acidarmor": ("Poison", 20, 0, "Self", "Defense", 2, "Acid Armor", "54f684818ea1eb9bdc795e7b20a9319755ee19aa893bf092be98aec44d9e320c"),
    "move.agility": ("Psychic", 30, 0, "Self", "Speed", 2, "Agility", "993cf4bb1cb8e719d7b57a74aa54acd6fac1575a6b49b97d5407408405e40335"),
    "move.amnesia": ("Psychic", 20, 0, "Self", "SpecialDefense", 2, "Amnesia", "036a03108fb92023ed91021307c8af1c57cb145007f0f75b2914d27c3524c4aa"),
    "move.harden": ("Normal", 30, 0, "Self", "Defense", 1, "Harden", "95d2d0395be674b415e72e46ee8f89e36d8ef4a8a5bf5f123676642e3819b569"),
    "move.irondefense": ("Steel", 15, 0, "Self", "Defense", 2, "Iron Defense", "335932eb4059a9e2b882e90babd7d68c19390ef7cbf02db686ba591a5b657c1b"),
    "move.scaryface": ("Normal", 10, 100, "SelectedOpponent", "Speed", -2, "Scary Face", "2e1538d02e2e24278a91d714f9b4ef2d03bcbf9e3f0f78a49e42352ff8cab98c"),
    "move.screech": ("Normal", 40, 85, "SelectedOpponent", "Defense", -2, "Screech", "0a702d646f75a8cfd05c5b1c1f8d9de2d6458b453eaefbc2c78af06d14b53f95"),
    "move.sharpen": ("Normal", 30, 0, "Self", "Attack", 1, "Sharpen", "9436c514c6fa087cbdf0541bc8f7c7b033fb1f089b759bc6f3258e20ea35f7f8"),
    "move.tailwhip": ("Normal", 30, 100, "FixedOpponentSpreadSet", "Defense", -1, "Tail Whip", "c656dc36e0f86469bfcbdb917f47256c948715b3407a156ddcebfef4aa689b65"),
    "move.withdraw": ("Water", 40, 0, "Self", "Defense", 1, "Withdraw", "32c75aff7bd5a0a6f85b68c478059c054ad5202679cd04c9284d6ab0f43b986c"),
})
DEX_PART2_MAJOR_STATUS_SECONDARY = MappingProxyType({
    "move.firepunch": ("Fire", "Physical", 75, 15, 100, "Condition.Burn", 10, True, "Fire Punch", "e6df996781822e97eca8119df58af21570c1278087eb774dcd869f441a9ffa52"),
    "move.icepunch": ("Ice", "Physical", 75, 15, 100, "Condition.Freeze", 10, True, "Ice Punch", "99337c6f1a836a931fd211b62b5270642441deaa190bbefdc76fadd363c18a8d"),
    "move.thunderpunch": ("Electric", "Physical", 75, 15, 100, "Condition.Paralysis", 10, True, "Thunder Punch", "7fa1240fcb51a5ed862d62d48c754fac68cbc0069bf4fc7dc3dc6ef8bab7a310"),
    "move.poisonsting": ("Poison", "Physical", 15, 35, 100, "Condition.Poison", 30, False, "Poison Sting", "0d75a8064e90774815af1ba1bf475a51d70b4cc81a1c7aa70037358241296273"),
    "move.thundershock": ("Electric", "Special", 40, 30, 100, "Condition.Paralysis", 10, False, "Thunder Shock", "0f6828aa6c289e7873873d1754c125976d5f2092f5e872f7fb04298cc22d743c"),
    "move.thunderbolt": ("Electric", "Special", 90, 15, 100, "Condition.Paralysis", 10, False, "Thunderbolt", "93b0a7ed2da4bfcc8bbc5d2fe39b40f6a18c8218edda87948bab1eb3c4f25055"),
    "move.sludge": ("Poison", "Special", 65, 20, 100, "Condition.Poison", 30, False, "Sludge", "00479f8c2de261f97fb24229bd4e62ebe46b4f373dd6c7735b6856f0d5134e19"),
    "move.fireblast": ("Fire", "Special", 110, 5, 85, "Condition.Burn", 10, False, "Fire Blast", "4979afbf1d187ece92671e63bcd5c187b1a5522a9003580c9a3f04858a08d687"),
    "move.poisonjab": ("Poison", "Physical", 80, 20, 100, "Condition.Poison", 30, True, "Poison Jab", "bba093073f0c07847c8beb9dbd26758dd9b7b79b8b0abf1297fbd5ea8652375a"),
    "move.gunkshot": ("Poison", "Physical", 120, 5, 80, "Condition.Poison", 30, False, "Gunk Shot", "7f52e4aaafd82a58c2c441b37f749826622cbc26597655f8e96d818e73eb097c"),
})
DEX_PART2_ALWAYS_HIT_PRIORITY = MappingProxyType({
    "Move.AerialAce": ("Flying", "Physical", 60, 20, True, 0, 0, True, "Aerial Ace", "69f19f3a2760adbf15325c2acf9d1cebc2cb73d05e4e44220b53a48caf3560ff"),
    "Move.AuraSphere": ("Fighting", "Special", 80, 20, True, 0, 0, False, "Aura Sphere", "25608603da75fb4fe8148c67fa8baac189494f6d1d77c0273d4c05fd4bcdac06"),
    "Move.FeintAttack": ("Dark", "Physical", 60, 20, True, 0, 0, True, "Feint Attack", "f2b653b8ae1e665909655bc01b285c5d07766d284011808b639b4918f2ad8105"),
    "Move.MagicalLeaf": ("Grass", "Special", 60, 20, True, 0, 0, False, "Magical Leaf", "7ee2dbf78d54c80027c26849a10974f99ba981b8c6c0a921313728fa17fdcb71"),
    "Move.MagnetBomb": ("Steel", "Physical", 60, 20, True, 0, 0, False, "Magnet Bomb", "18b58d8d12040dde5106a379725850112fb4d7e0b645060820dea9f6ca52b918"),
    "Move.ShadowPunch": ("Ghost", "Physical", 60, 20, True, 0, 0, True, "Shadow Punch", "4b45871b3d92dc0721d01096e3c4fb12e2413413c6192a1287daa70ba5c50f41"),
    "Move.ShockWave": ("Electric", "Special", 60, 20, True, 0, 0, False, "Shock Wave", "04b096dbbec4b8335e44cdbd320af65dc7f326b453406fa57157fe0dbbc89d76"),
    "Move.AquaJet": ("Water", "Physical", 40, 20, False, 100, 1, True, "Aqua Jet", "dedece0ae9f059c945754b90fd9eb2ca78b28215d31d7b7d51b41df2b4adb1f1"),
    "Move.BulletPunch": ("Steel", "Physical", 40, 30, False, 100, 1, True, "Bullet Punch", "5995fce3e7026d3352b636b73f10a040ec9a5db548ab9c9aaf34adc3fc4a8ed1"),
    "Move.ExtremeSpeed": ("Normal", "Physical", 80, 5, False, 100, 2, True, "Extreme Speed", "c2094dd474f44a5a7446a9405faefaa5a1cfe4e69b9350db0bd5114a0eaabdf4"),
    "Move.IceShard": ("Ice", "Physical", 40, 30, False, 100, 1, False, "Ice Shard", "ef51504b043bd32837587ce6fcdca20895e743a0bc30fa87ffbec899fa0789b5"),
    "Move.MachPunch": ("Fighting", "Physical", 40, 30, False, 100, 1, True, "Mach Punch", "3b67e24cad13fa97f4dee4aeda95435f8ce22a8ce54d404ee8a57368f2a648b7"),
    "Move.VacuumWave": ("Fighting", "Special", 40, 30, False, 100, 1, False, "Vacuum Wave", "a6082faeaeaee00c54c17b728b880c7b584a2d2820498005c29cace328c05f08"),
    "Move.VitalThrow": ("Fighting", "Physical", 70, 10, True, 0, -1, True, "Vital Throw", "778b5e63843b1286f823b36eca79daba0d27b419f1aa23f721e59cb04cd6fccc"),
})
DEX_PART2_SINGLE_STAT_STAGES = MappingProxyType({
    "Move.Meditate": ("Psychic", 40, 0, "Self", "Attack", 1, "Meditate", "b75d1e74bb791093d26e06c017e83fb25ec7fb64d664231e021f0c138831b654"),
    "Move.Barrier": ("Psychic", 20, 0, "Self", "Defense", 2, "Barrier", "964a9ece71e19ad3e4e78a1126acdab93377e067448119a26ccb02f7e15c319c"),
    "Move.RockPolish": ("Rock", 20, 0, "Self", "Speed", 2, "Rock Polish", "3605ede90c46e02204bb2628046e59a4ee64eb43a49b0ca005103b581e7298bc"),
    "Move.Kinesis": ("Psychic", 15, 80, "SelectedOpponent", "Accuracy", -1, "Kinesis", "04734430ceea42b558a1e53d6c9965f035f70c3a5b626cad0241368c7317350b"),
    "Move.Smokescreen": ("Normal", 20, 100, "SelectedOpponent", "Accuracy", -1, "Smokescreen", "3735883be49b87d024019c358a91776e0d6f41d220497fd2c325c611eaf4e4b6"),
    "Move.FakeTears": ("Dark", 20, 100, "SelectedOpponent", "SpecialDefense", -2, "Fake Tears", "2b9a5c5bc2c0ab910b4bba9bd1a0787bbdf7648dbb6ca62b0fa49f1e047c1817"),
})
DEX_PART2_MINIMIZE_PARALYSIS = MappingProxyType({
    "Move.Minimize": ("Normal", "Status", 0, 10, 0, False, "Minimize", "89b6db9cf89f57028e266e1af8e2bef65ce24637a07aab31f1c26e63782d8969"),
    "Move.BodySlam": ("Normal", "Physical", 85, 15, 100, True, "Body Slam", "87c7fadbcd8ea1eac1e92c7c9e0f306256ad385f38db0a2956355999d476ca97"),
    "Move.Discharge": ("Electric", "Special", 80, 15, 100, False, "Discharge", "887509de571206f5729a38a06775533abd62ee19d2a4bfbb50327a0f22ec9cdf"),
    "Move.DragonBreath": ("Dragon", "Special", 60, 20, 100, False, "Dragon Breath", "adb648ddfefbe64e6c815d6608dc1a41f69b304a779419d59c78cfba600f7472"),
    "Move.Lick": ("Ghost", "Physical", 30, 30, 100, True, "Lick", "fbf32212bf8c0d943cc078f0cf8872455ecf9839425b3b516ecf941f88461ce3"),
    "Move.Spark": ("Electric", "Physical", 65, 20, 100, True, "Spark", "2ed8e4c9f8f3c00fef50efc22df1ed0c29f3acb8a291c7975de465f62634ec6b"),
    "Move.ZapCannon": ("Electric", "Special", 120, 5, 50, False, "Zap Cannon", "250842bfc60f796d92a29507b9fd7a7c2176c8c515068b401b8cb07b0cfaaf84"),
})
DEX_PART2_EVASION_SPREAD_STAT_STAGES = MappingProxyType({
    "Move.DoubleTeam": (15, True, 0, "Self", [], "User", "Evasion", 1,
                        "Double Team", "403947b12415632f2d04a5ba4fac22535bc8c98adfd6bf6b892b4a85d8d03b0c"),
    "Move.Growl": (40, False, 100, "FixedOpponentSpreadSet",
                   ["BlockedByProtect", "BypassesSubstitute"], "AllResolvedTargets",
                   "Attack", -1, "Growl", "31c43ff179a69da8ad5a2bfd20e32d687ffba10cfdd3762ca90ca2537a6fa918"),
    "Move.SweetScent": (20, False, 100, "FixedOpponentSpreadSet",
                        ["BlockedByProtect"], "AllResolvedTargets", "Evasion", -2,
                        "Sweet Scent", "2317f5b38918c0ae489221ecedb7ab6d1cbfabdcb627098a08d4fcd575004336"),
})
DEX_PART2_SELF_HEAL = MappingProxyType({
    "Move.SoftBoiled": ("Soft-Boiled", "04183f3dcb992d934e684178ab45dc843f8289348b55446eb678cf7e511f9361"),
    "Move.SlackOff": ("Slack Off", "0ff00eef135f302d8db09d7e544157f017618a4fb3a010ae83fd005683491ac9"),
})
ALLY_SWITCH_EXCLUSION_REASON = "Ally Switch is unavailable in Single Battle: it needs another active ally to switch places with."

TYPES = (
    "Normal", "Fire", "Water", "Electric", "Grass", "Ice", "Fighting",
    "Poison", "Ground", "Flying", "Psychic", "Bug", "Rock", "Ghost",
    "Dragon", "Dark", "Steel", "Fairy",
)
NATURE_STATS = {"None", "Attack", "Defense", "SpecialAttack", "SpecialDefense", "Speed"}
BATTLE_STATS = {"None", "Attack", "Defense", "SpecialAttack", "SpecialDefense", "Speed", "Accuracy", "Evasion"}
MOVE_CATEGORIES = {"Physical", "Special", "Status"}
TARGET_CLASSES = {
    "Self", "SelectedAlly", "SelectedOpponent", "AnySelectedBattler",
    "RandomLegalOpponent", "UserSide", "OpponentSide", "BothSides", "Field",
    "FixedSpreadSet", "SelectedOtherBattler", "FixedOpponentSpreadSet",
}
BATTLER_TARGET_CLASSES = {
    "Self", "SelectedAlly", "SelectedOpponent", "AnySelectedBattler",
    "RandomLegalOpponent", "FixedSpreadSet", "SelectedOtherBattler",
    "FixedOpponentSpreadSet",
}
RESOLVED_OTHER_TARGET_CLASSES = {
    "SelectedOpponent", "RandomLegalOpponent", "SelectedOtherBattler",
}
EFFECT_KINDS = {
    "Damage", "ApplyCondition", "ModifyStatStage", "Heal", "Drain", "Recoil",
    "MultiHit", "SetFieldCondition", "SetSideCondition", "Switch", "ChangeItem",
    "Charge", "Recharge", "Protect", "SemiInvulnerability", "RemoveCondition",
    "RegisterTargetRedirection", "RegisterAllyActionPowerModifier",
}
EFFECT_TARGETS = {"User", "ResolvedTarget", "AllResolvedTargets", "UserSide", "TargetSide", "BothSides", "Field"}
MOVE_FLAGS = {
    "MakesContact", "BlockedByProtect", "BypassesProtect", "BypassesSubstitute",
    "ThawsUser", "ThawsTarget", "Unencoreable", "AlwaysCritical", "NeverCritical",
    "UsesPerHitAccuracy", "TypelessDamage", "ReachesAirborneSemiInvulnerableTarget",
    "DoublesPowerAgainstAirborneSemiInvulnerableTarget", "BreaksProtection",
    "BypassesSideProtection", "ReducedByGrassyTerrain", "RespectsTypeImmunity",
    "Powder", "PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy",
    "SkipsChargeInSun", "HalvesPowerInRainSandstormOrSnow",
    "RainAlwaysHitsSunAccuracyFifty", "MinimizedTargetHitAndDamage",
}
EFFECT_FLAGS = {"BypassesSubstitute", "UsesActualDamage", "MinimumOne", "StopOnFaint", "PerHit", "OptionalIfAbsent", "OptionalIfPresent"}
HELD_OPERATIONS = {"None", "RemoveCurrent", "ExchangeCurrent", "TransferCurrent", "RestoreLastConsumed"}
ITEM_KINDS = {"Held", "Battle", "Capture"}
CONDITION_KINDS = {"MajorStatus", "Volatile", "Weather", "Terrain", "Hazard", "Screen", "Room", "SideCondition"}
PREFIXES = {
    "species_forms": "Species.", "natures": "Nature.", "moves": "Move.",
    "abilities": "Ability.", "items": "Item.", "conditions": "Condition.",
    "display_names": "Species.", "move_presentations": "Move.",
    "item_presentations": "Item.",
    "runtime_scenario": "", "single_battle_move_exclusions": "Move.",
    "move_learnsets": "Learnset.",
}
ROW_FIELDS = {
    "species_forms": {"Name", "PrimaryType", "SecondaryType", "BaseHP", "BaseAttack", "BaseDefense", "BaseSpecialAttack", "BaseSpecialDefense", "BaseSpeed", "CatchRate", "AbilityIds"},
    "natures": {"Name", "BoostedStat", "ReducedStat"},
    "moves": {"Name", "Type", "Category", "Power", "bAlwaysHits", "Accuracy", "bUsesPP", "BasePP", "bAllowsPPBoosts", "Priority", "TargetClass", "Flags", "Effects"},
    "abilities": {"Name"},
    "items": {"Name", "Kind", "bCanBeTakenByMove"},
    "conditions": {"Name", "Kind"},
    "type_chart": {"Name", "Entries"},
    "display_names": {"Name", "DisplayName"},
    "move_presentations": {"Name", "DisplayName", "ShortDescription"},
    "item_presentations": {"Name", "Category", "DisplayName", "Description"},
    "move_learnsets": {"Name", "SpeciesFormId", "RulesetId", "LevelUpMoves", "EvolutionMoves"},
    "single_battle_move_exclusions": {"Name", "Reason"},
}
EFFECT_FIELDS = {"Order", "Kind", "Target", "ConditionId", "ItemId", "HeldItemOperation", "Stat", "ChanceNumerator", "ChanceDenominator", "MagnitudeNumerator", "MagnitudeDenominator", "MinimumCount", "MaximumCount", "DurationTurns", "LayerCount", "Flags"}
ID_PATTERN = re.compile(r"^[A-Za-z][A-Za-z0-9]*\.[A-Za-z][A-Za-z0-9]*$")


@dataclass(frozen=True, order=True)
class Diagnostic:
    family: str
    row: str
    field: str
    code: str
    message: str


@dataclass(frozen=True)
class ValidationResult:
    diagnostics: tuple[Diagnostic, ...]
    counts: Mapping[str, int]
    source_sha256: Mapping[str, str]
    pinned_manifest_sha256: str
    import_families: tuple[str, ...]

    @property
    def is_valid(self) -> bool:
        return not self.diagnostics

    def to_dict(self) -> dict[str, Any]:
        return {
            "valid": self.is_valid,
            "counts": dict(sorted(self.counts.items())),
            "sourceSha256": dict(sorted(self.source_sha256.items())),
            "pinnedManifestSha256": self.pinned_manifest_sha256,
            "importFamilies": list(self.import_families),
            "diagnostics": [asdict(item) for item in self.diagnostics],
        }


def _diag(items: list[Diagnostic], family: str, row: object, field: str, code: str, message: str) -> None:
    items.append(Diagnostic(family, str(row), field, code, message))


def _is_int(value: object) -> bool:
    return type(value) is int


def _check_fields(items: list[Diagnostic], family: str, row_name: object, value: object, expected: set[str], field: str = "row") -> bool:
    if not isinstance(value, dict):
        _diag(items, family, row_name, field, "field.type", "Expected an object.")
        return False
    prefix = "" if field == "row" else f"{field}."
    for missing in sorted(expected - set(value)):
        _diag(items, family, row_name, f"{prefix}{missing}", "field.missing", "Required field is missing.")
    for extra in sorted(set(value) - expected):
        _diag(items, family, row_name, f"{prefix}{extra}", "field.extra", "Unknown field is not allowed.")
    return set(value) == expected


def _check_enum(items: list[Diagnostic], family: str, row: object, field: str, value: object, allowed: set[str] | Sequence[str]) -> bool:
    if not isinstance(value, str):
        _diag(items, family, row, field, "field.type", "Expected a string enum name.")
        return False
    if value not in allowed:
        _diag(items, family, row, field, "enum.unknown", f"Unknown enum name '{value}'.")
        return False
    return True


def _check_int(items: list[Diagnostic], family: str, row: object, field: str, value: object, minimum: int, maximum: int) -> bool:
    if not _is_int(value):
        _diag(items, family, row, field, "field.type", "Expected an integer.")
        return False
    if value < minimum or value > maximum:
        _diag(items, family, row, field, "range.invalid", f"Expected {minimum} through {maximum}.")
        return False
    return True


def _check_bool(items: list[Diagnostic], family: str, row: object, field: str, value: object) -> bool:
    if type(value) is not bool:
        _diag(items, family, row, field, "field.type", "Expected a boolean.")
        return False
    return True


def _check_id(items: list[Diagnostic], family: str, row: object, field: str, value: object, prefix: str, allow_none: bool = False) -> bool:
    if allow_none and value == "None":
        return True
    if not isinstance(value, str) or not ID_PATTERN.fullmatch(value):
        _diag(items, family, row, field, "identity.invalid", "Expected a stable dotted identifier.")
        return False
    if not value.startswith(prefix):
        _diag(items, family, row, field, "family.mismatch", f"Expected the '{prefix}' family.")
        return False
    return True


def validate_import_allowlist(families: Sequence[str]) -> tuple[Diagnostic, ...]:
    items: list[Diagnostic] = []
    seen: set[str] = set()
    for index, family in enumerate(families):
        if family in seen:
            _diag(items, "import", index, "family", "allowlist.duplicate", f"Duplicate family '{family}'.")
        seen.add(family)
        if family in VALIDATE_ONLY_FAMILIES:
            _diag(items, "import", index, "family", "allowlist.validate_only", f"'{family}' is validate-only.")
        elif family not in IMPORTABLE_FAMILIES:
            _diag(items, "import", index, "family", "allowlist.unknown", f"Unknown mutable family '{family}'.")
    if tuple(families) not in APPROVED_IMPORT_PROFILES:
        _diag(
            items,
            "import",
            "allowlist",
            "families",
            "allowlist.incomplete",
            "The allowlist must match an approved import profile in canonical order.",
        )
    return tuple(sorted(items))


def _rows(items: list[Diagnostic], family: str, document: object) -> list[dict[str, Any]]:
    if not isinstance(document, list):
        _diag(items, family, "document", "document", "document.type", "Expected a JSON array.")
        return []
    if len(document) != EXPECTED_COUNTS[family]:
        _diag(items, family, "document", "count", "count.mismatch", f"Expected exactly {EXPECTED_COUNTS[family]} rows, got {len(document)}.")
    result: list[dict[str, Any]] = []
    for index, row in enumerate(document):
        if isinstance(row, dict):
            result.append(row)
        else:
            _diag(items, family, index, "row", "field.type", "Expected an object row.")
    return result


def _index_names(items: list[Diagnostic], family: str, rows: list[dict[str, Any]]) -> dict[str, dict[str, Any]]:
    result: dict[str, dict[str, Any]] = {}
    for index, row in enumerate(rows):
        name = row.get("Name")
        if not isinstance(name, str) or not name:
            _diag(items, family, index, "Name", "identity.invalid", "Name must be a non-empty string.")
            continue
        if family not in {"type_chart", "runtime_scenario", "move_learnsets"}:
            _check_id(items, family, name, "Name", name, PREFIXES[family])
        key = name.casefold()
        if key in result:
            _diag(items, family, name, "Name", "identity.duplicate", "Name is not unique under case folding.")
        else:
            result[key] = row
    return result


def _validate_simple_families(items: list[Diagnostic], docs: Mapping[str, object]) -> dict[str, dict[str, dict[str, Any]]]:
    indexes: dict[str, dict[str, dict[str, Any]]] = {}
    for family in SOURCE_FILES:
        rows = _rows(items, family, docs.get(family))
        indexes[family] = _index_names(items, family, rows)
        if family != "runtime_scenario":
            for index, row in enumerate(rows):
                _check_fields(items, family, row.get("Name", index), row, ROW_FIELDS[family])
    return indexes


def _validate_species(items: list[Diagnostic], rows: list[dict[str, Any]], abilities: set[str]) -> None:
    for index, row in enumerate(rows):
        name = row.get("Name", index)
        _check_enum(items, "species_forms", name, "PrimaryType", row.get("PrimaryType"), set(TYPES))
        secondary = row.get("SecondaryType")
        if secondary != "None":
            _check_enum(items, "species_forms", name, "SecondaryType", secondary, set(TYPES))
            if secondary == row.get("PrimaryType"):
                _diag(items, "species_forms", name, "SecondaryType", "range.invalid", "Secondary type must differ from primary type.")
        for field in ("BaseHP", "BaseAttack", "BaseDefense", "BaseSpecialAttack", "BaseSpecialDefense", "BaseSpeed"):
            _check_int(items, "species_forms", name, field, row.get(field), 1, 255)
        _check_int(items, "species_forms", name, "CatchRate", row.get("CatchRate"), 1, 255)
        choices = row.get("AbilityIds")
        if not isinstance(choices, list) or not 1 <= len(choices) <= 3:
            _diag(items, "species_forms", name, "AbilityIds", "range.invalid", "Expected one through three Ability IDs.")
            continue
        seen: set[str] = set()
        for choice_index, choice in enumerate(choices):
            if _check_id(items, "species_forms", name, f"AbilityIds[{choice_index}]", choice, "Ability."):
                folded = choice.casefold()
                if folded in seen:
                    _diag(items, "species_forms", name, f"AbilityIds[{choice_index}]", "identity.duplicate", "Ability choice is duplicated.")
                elif folded not in abilities:
                    _diag(items, "species_forms", name, f"AbilityIds[{choice_index}]", "reference.missing", f"Unknown Ability '{choice}'.")
                seen.add(folded)


def _validate_natures(items: list[Diagnostic], rows: list[dict[str, Any]]) -> None:
    for index, row in enumerate(rows):
        name = row.get("Name", index)
        boosted = row.get("BoostedStat")
        reduced = row.get("ReducedStat")
        valid_boost = _check_enum(items, "natures", name, "BoostedStat", boosted, NATURE_STATS)
        valid_reduce = _check_enum(items, "natures", name, "ReducedStat", reduced, NATURE_STATS)
        if valid_boost and valid_reduce and not ((boosted == reduced == "None") or (boosted != "None" and reduced != "None" and boosted != reduced)):
            _diag(items, "natures", name, "BoostedStat/ReducedStat", "range.invalid", "Nature must be neutral or use two distinct non-None stats.")


def _validate_flags(items: list[Diagnostic], family: str, row: object, field: str, value: object, allowed: set[str]) -> set[str]:
    if not isinstance(value, list):
        _diag(items, family, row, field, "field.type", "Expected an array of flag names.")
        return set()
    seen: set[str] = set()
    for index, flag in enumerate(value):
        if not isinstance(flag, str) or flag not in allowed:
            _diag(items, family, row, f"{field}[{index}]", "flag.unknown", f"Unknown flag '{flag}'.")
        elif flag in seen:
            _diag(items, family, row, f"{field}[{index}]", "flag.duplicate", f"Duplicate flag '{flag}'.")
        seen.add(flag) if isinstance(flag, str) else None
    return seen


def _condition_compatible(kind: str, condition_kind: str) -> bool:
    allowed = {
        "ApplyCondition": {"MajorStatus", "Volatile"},
        "SetFieldCondition": {"Weather", "Terrain", "Room"},
        "SetSideCondition": {"Hazard", "Screen", "SideCondition"},
        "Charge": {"Volatile"}, "Recharge": {"Volatile"},
        "Protect": {"Volatile"}, "SemiInvulnerability": {"Volatile"},
        "RemoveCondition": CONDITION_KINDS,
    }
    return condition_kind in allowed.get(kind, set())


def _primary_chance(effect: Mapping[str, Any]) -> bool:
    return (
        effect.get("ChanceNumerator") == 1
        and effect.get("ChanceDenominator") == 1
    )


def _removal_target_compatible(target: object, condition_kind: object) -> bool:
    if condition_kind in {"MajorStatus", "Volatile"}:
        return target in {"User", "ResolvedTarget", "AllResolvedTargets"}
    if condition_kind in {"Weather", "Terrain", "Room"}:
        return target == "Field"
    if condition_kind in {"Hazard", "Screen", "SideCondition"}:
        return target in {"UserSide", "TargetSide", "BothSides"}
    return False


def _registration_effect_is_canonical(
    effect: Mapping[str, Any], kind: str
) -> bool:
    target = (
        "User"
        if kind == "RegisterTargetRedirection"
        else "ResolvedTarget"
    )
    common = (
        effect.get("Order") == 0
        and effect.get("Kind") == kind
        and effect.get("Target") == target
        and _primary_chance(effect)
        and effect.get("ConditionId") == "None"
        and effect.get("ItemId") == "None"
        and effect.get("HeldItemOperation") == "None"
        and effect.get("Stat") == "None"
        and effect.get("MinimumCount") == 0
        and effect.get("MaximumCount") == 0
        and effect.get("DurationTurns") == 0
        and effect.get("LayerCount") == 0
        and effect.get("Flags") == []
    )
    if not common:
        return False
    numerator = effect.get("MagnitudeNumerator")
    denominator = effect.get("MagnitudeDenominator")
    if kind == "RegisterTargetRedirection":
        return numerator == 0 and denominator == 1
    if not _is_int(numerator) or not _is_int(denominator):
        return False
    product = numerator * 4096
    return (
        numerator > 0
        and denominator > 0
        and product % denominator == 0
        and 0 < product // denominator <= 131072
    )


def _validate_move_rule_flags(
    items: list[Diagnostic], move: Mapping[str, Any], flags: set[str]
) -> None:
    name = move.get("Name", "unknown")
    target_class = move.get("TargetClass")
    category = move.get("Category")
    damaging = category in {"Physical", "Special"}
    hit_flags = {
        "RespectsTypeImmunity",
        "Powder",
        "PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy",
    }
    if flags & hit_flags and target_class not in BATTLER_TARGET_CLASSES:
        _diag(items, "moves", name, "Flags", "effect.incompatible", "Hit-rule flags require a battler target class.")
    if "RespectsTypeImmunity" in flags and category != "Status":
        _diag(items, "moves", name, "Flags", "effect.incompatible", "RespectsTypeImmunity is valid only on status moves.")
    if "PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy" in flags:
        if category != "Status" or move.get("Type") != "Poison":
            _diag(items, "moves", name, "Flags", "effect.incompatible", "The Poison-user bypass requires a Poison status move.")
        if move.get("bAlwaysHits") is not False or not (
            _is_int(move.get("Accuracy"))
            and 1 <= move["Accuracy"] <= 100
        ):
            _diag(items, "moves", name, "Flags", "effect.incompatible", "The Poison-user bypass requires ordinary numeric accuracy.")

    effects = [
        effect for effect in move.get("Effects", [])
        if isinstance(effect, dict)
    ]
    charge = [effect for effect in effects if effect.get("Kind") == "Charge"]
    damage = [effect for effect in effects if effect.get("Kind") == "Damage"]
    canonical_charge = (
        len(charge) == 1
        and len(damage) == 1
        and _is_int(charge[0].get("Order"))
        and _is_int(damage[0].get("Order"))
        and 0 <= charge[0]["Order"] < damage[0]["Order"]
        and charge[0].get("Target") == "User"
        and _primary_chance(charge[0])
        and charge[0].get("ConditionId") == "Condition.Charging"
    )
    if "SkipsChargeInSun" in flags and (
        not damaging or not canonical_charge
    ):
        _diag(items, "moves", name, "Flags", "effect.incompatible", "SkipsChargeInSun requires one canonical primary charge before damage.")
    if "HalvesPowerInRainSandstormOrSnow" in flags and not damaging:
        _diag(items, "moves", name, "Flags", "effect.incompatible", "The weather power modifier requires a damaging move.")
    if "RainAlwaysHitsSunAccuracyFifty" in flags and (
        not damaging
        or target_class not in BATTLER_TARGET_CLASSES
        or move.get("Accuracy") != 70
        or move.get("bAlwaysHits") is not False
        or "UsesPerHitAccuracy" in flags
    ):
        _diag(items, "moves", name, "Flags", "effect.incompatible", "The weather accuracy rule requires an ordinary 70-accuracy battler-targeting damaging move.")


def _validate_held_item_operations(
    items: list[Diagnostic], move: Mapping[str, Any], effects: Sequence[object]
) -> None:
    name = move.get("Name", "unknown")
    operation_count = 0
    has_earlier_damage = False
    valid = True
    for index, effect in enumerate(effects):
        if not isinstance(effect, dict):
            continue
        kind = effect.get("Kind")
        operation = effect.get("HeldItemOperation")
        item_id = effect.get("ItemId")
        if kind == "ChangeItem":
            legacy = operation == "None" and item_id != "None"
            if operation != "None":
                operation_count += 1
                base = (
                    operation in HELD_OPERATIONS
                    and item_id == "None"
                    and "PerHit" not in effect.get("Flags", [])
                    and index == len(effects) - 1
                )
                if operation in {"RemoveCurrent", "TransferCurrent"}:
                    shape = (
                        move.get("Category") in {"Physical", "Special"}
                        and has_earlier_damage
                        and move.get("TargetClass")
                        in RESOLVED_OTHER_TARGET_CLASSES
                        and effect.get("Target") == "ResolvedTarget"
                    )
                elif operation == "ExchangeCurrent":
                    shape = (
                        move.get("Category") == "Status"
                        and not has_earlier_damage
                        and move.get("TargetClass")
                        in RESOLVED_OTHER_TARGET_CLASSES
                        and effect.get("Target") == "ResolvedTarget"
                    )
                elif operation == "RestoreLastConsumed":
                    shape = (
                        move.get("Category") == "Status"
                        and not has_earlier_damage
                        and move.get("TargetClass") == "Self"
                        and effect.get("Target") == "User"
                    )
                else:
                    shape = False
                valid = valid and base and shape
            elif not legacy:
                valid = False
        elif item_id != "None" or operation != "None":
            valid = False
        if kind == "Damage":
            has_earlier_damage = True
    if not valid or operation_count > 1:
        _diag(items, "moves", name, "Effects.HeldItemOperation", "effect.incompatible", "Held-item descriptors do not match an approved legacy or operation-specific shape.")


def _validate_effect(items: list[Diagnostic], move: dict[str, Any], effect: object, effect_index: int, conditions: Mapping[str, dict[str, Any]], item_ids: set[str]) -> None:
    name = move.get("Name", "unknown")
    field = f"Effects[{effect_index}]"
    if not _check_fields(items, "moves", name, effect, EFFECT_FIELDS, field):
        if not isinstance(effect, dict):
            return
    assert isinstance(effect, dict)
    kind = effect.get("Kind")
    target = effect.get("Target")
    _check_int(items, "moves", name, f"{field}.Order", effect.get("Order"), 0, 255)
    kind_valid = _check_enum(items, "moves", name, f"{field}.Kind", kind, EFFECT_KINDS)
    target_valid = _check_enum(items, "moves", name, f"{field}.Target", target, EFFECT_TARGETS)
    _check_enum(items, "moves", name, f"{field}.HeldItemOperation", effect.get("HeldItemOperation"), HELD_OPERATIONS)
    _check_enum(items, "moves", name, f"{field}.Stat", effect.get("Stat"), BATTLE_STATS)
    effect_flags = _validate_flags(items, "moves", name, f"{field}.Flags", effect.get("Flags"), EFFECT_FLAGS)
    for key, low, high in (("ChanceNumerator", 1, 100), ("ChanceDenominator", 1, 100), ("MagnitudeNumerator", -1000, 1000), ("MagnitudeDenominator", 1, 1000), ("MinimumCount", 0, 255), ("MaximumCount", 0, 255), ("DurationTurns", 0, 255), ("LayerCount", 0, 3)):
        _check_int(items, "moves", name, f"{field}.{key}", effect.get(key), low, high)
    chance = (effect.get("ChanceNumerator"), effect.get("ChanceDenominator"))
    if all(_is_int(v) for v in chance) and chance != (1, 1) and not (chance[1] == 100 and 1 <= chance[0] <= 100):
        _diag(items, "moves", name, f"{field}.Chance", "range.invalid", "Chance must be 1/1 or an independent percentage over 100.")
    condition_id = effect.get("ConditionId")
    item_id = effect.get("ItemId")
    requires_condition = kind in {"ApplyCondition", "SetFieldCondition", "SetSideCondition", "Charge", "Recharge", "Protect", "SemiInvulnerability", "RemoveCondition"}
    condition = None
    if requires_condition:
        if _check_id(items, "moves", name, f"{field}.ConditionId", condition_id, "Condition."):
            condition = conditions.get(str(condition_id).casefold())
            if condition is None:
                _diag(items, "moves", name, f"{field}.ConditionId", "reference.missing", f"Unknown Condition '{condition_id}'.")
            elif kind_valid and not _condition_compatible(str(kind), str(condition.get("Kind"))):
                _diag(items, "moves", name, f"{field}.ConditionId", "effect.incompatible", "Condition family is incompatible with the effect kind.")
            elif kind == "RemoveCondition" and not _removal_target_compatible(
                target, condition.get("Kind")
            ):
                _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "The removal target is incompatible with the condition family.")
    elif condition_id != "None":
        _diag(items, "moves", name, f"{field}.ConditionId", "effect.incompatible", "This effect kind cannot carry a Condition ID.")
    if kind == "ChangeItem":
        if _check_id(items, "moves", name, f"{field}.ItemId", item_id, "Item.", allow_none=True) and item_id != "None" and str(item_id).casefold() not in item_ids:
            _diag(items, "moves", name, f"{field}.ItemId", "reference.missing", f"Unknown Item '{item_id}'.")
    elif item_id != "None":
        _diag(items, "moves", name, f"{field}.ItemId", "effect.incompatible", "This effect kind cannot carry an Item ID.")
    battler_target = move.get("TargetClass") in BATTLER_TARGET_CLASSES
    if kind == "Damage" and (target not in {"ResolvedTarget", "AllResolvedTargets"} or not battler_target or chance != (1, 1)):
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "Damage requires a resolved battler target and primary chance.")
    if kind in {"ApplyCondition", "ModifyStatStage", "Heal", "Switch", "ChangeItem"} and not (target == "User" or (target in {"ResolvedTarget", "AllResolvedTargets"} and battler_target)):
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "Effect target is incompatible with the move target class.")
    required_targets = {
        "Drain": "User", "Recoil": "User", "Charge": "User", "Recharge": "User",
        "Protect": "User", "SemiInvulnerability": "User",
        "RegisterTargetRedirection": "User", "RegisterAllyActionPowerModifier": "ResolvedTarget",
        "SetFieldCondition": "Field",
    }
    if kind in required_targets and target_valid and target != required_targets[kind]:
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", f"{kind} requires target {required_targets[kind]}.")
    if kind == "SetFieldCondition" and move.get("TargetClass") != "Field":
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "SetFieldCondition requires the Field move target class.")
    if kind == "SetSideCondition" and target not in {"UserSide", "TargetSide", "BothSides"}:
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "Side conditions require a side target.")
    if (
        kind in {"SetSideCondition", "RemoveCondition"}
        and target == "TargetSide"
        and move.get("TargetClass") == "Field"
    ):
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "A Field-targeting move cannot resolve TargetSide.")
    if (
        kind == "RemoveCondition"
        and condition is not None
        and condition.get("Kind") in {"MajorStatus", "Volatile"}
        and target in {"ResolvedTarget", "AllResolvedTargets"}
        and not battler_target
    ):
        _diag(items, "moves", name, f"{field}.Target", "target.incompatible", "Battler condition removal requires a battler target class.")
    if kind == "ModifyStatStage":
        if effect.get("Stat") == "None" or effect.get("MagnitudeNumerator") == 0 or effect.get("MagnitudeDenominator") != 1:
            _diag(items, "moves", name, f"{field}.Stat", "range.invalid", "Stat changes require a known stat and non-zero integer magnitude.")
    elif effect.get("Stat") != "None":
        _diag(items, "moves", name, f"{field}.Stat", "effect.incompatible", "Only stat-stage effects may specify Stat.")
    if kind in {"Heal", "Drain", "Recoil"} and (_is_int(effect.get("MagnitudeNumerator")) and _is_int(effect.get("MagnitudeDenominator"))) and (effect["MagnitudeNumerator"] <= 0 or (effect["MagnitudeDenominator"] > 1 and effect["MagnitudeNumerator"] > effect["MagnitudeDenominator"])):
        _diag(items, "moves", name, f"{field}.Magnitude", "range.invalid", "Fractional magnitude must be positive and at most one.")
    if kind == "MultiHit" and (effect.get("MinimumCount"), effect.get("MaximumCount")) not in {(2, 2), (3, 3), (4, 4), (5, 5), (2, 5)}:
        _diag(items, "moves", name, f"{field}.Count", "range.invalid", "Multi-hit count must be fixed 2-5 or range 2-5.")
    if "OptionalIfAbsent" in effect_flags and kind != "RemoveCondition":
        _diag(items, "moves", name, f"{field}.Flags", "effect.incompatible", "OptionalIfAbsent is valid only for RemoveCondition.")
    if "OptionalIfPresent" in effect_flags and (
        effect_flags != {"OptionalIfPresent"} or kind != "ApplyCondition"
        or target != "User" or move.get("TargetClass") != "Self"
        or chance != (1, 1) or condition is None
        or condition.get("Kind") != "Volatile"
    ):
        _diag(items, "moves", name, f"{field}.Flags", "effect.incompatible",
              "OptionalIfPresent requires a certain self volatile application.")
    if "PerHit" in effect_flags and (
        move.get("Category") == "Status"
        or chance == (1, 1)
        or kind in {"Damage", "MultiHit", "Drain", "Recoil"}
    ):
        _diag(items, "moves", name, f"{field}.Flags", "effect.incompatible", "PerHit requires a non-primary secondary effect on a damaging move.")


def _validate_moves(items: list[Diagnostic], rows: list[dict[str, Any]], conditions: Mapping[str, dict[str, Any]], item_ids: set[str]) -> None:
    for index, move in enumerate(rows):
        name = move.get("Name", index)
        _check_enum(items, "moves", name, "Type", move.get("Type"), set(TYPES))
        category_valid = _check_enum(items, "moves", name, "Category", move.get("Category"), MOVE_CATEGORIES)
        _check_enum(items, "moves", name, "TargetClass", move.get("TargetClass"), TARGET_CLASSES)
        flags = _validate_flags(items, "moves", name, "Flags", move.get("Flags"), MOVE_FLAGS)
        for field in ("bAlwaysHits", "bUsesPP", "bAllowsPPBoosts"):
            _check_bool(items, "moves", name, field, move.get(field))
        power_valid = _check_int(items, "moves", name, "Power", move.get("Power"), 0, 1000)
        accuracy_valid = _check_int(items, "moves", name, "Accuracy", move.get("Accuracy"), 0, 100)
        base_pp_valid = _check_int(items, "moves", name, "BasePP", move.get("BasePP"), 0, 64)
        _check_int(items, "moves", name, "Priority", move.get("Priority"), -7, 5)
        if category_valid and power_valid and ((move.get("Category") == "Status" and move.get("Power") != 0) or (move.get("Category") in {"Physical", "Special"} and move["Power"] < 1)):
            _diag(items, "moves", name, "Power", "range.invalid", "Status power must be zero; damaging power must be positive.")
        if type(move.get("bAlwaysHits")) is bool and accuracy_valid and ((move["bAlwaysHits"] and move["Accuracy"] != 0) or (not move["bAlwaysHits"] and not 1 <= move["Accuracy"] <= 100)):
            _diag(items, "moves", name, "Accuracy", "range.invalid", "Always-hit moves use 0; other moves use 1 through 100.")
        if type(move.get("bUsesPP")) is bool and base_pp_valid and ((move["bUsesPP"] and not 1 <= move["BasePP"] <= 64) or (not move["bUsesPP"] and (move["BasePP"] != 0 or move.get("bAllowsPPBoosts") is not False))):
            _diag(items, "moves", name, "BasePP", "range.invalid", "PP fields are inconsistent.")
        if "AlwaysCritical" in flags and "NeverCritical" in flags:
            _diag(items, "moves", name, "Flags", "effect.incompatible", "AlwaysCritical and NeverCritical conflict.")
        if "TypelessDamage" in flags:
            _diag(items, "moves", name, "Flags", "effect.incompatible", "TypelessDamage is not approved for canonical content.")
        if "MinimizedTargetHitAndDamage" in flags and (
            move.get("Category") not in {"Physical", "Special"}
            or move.get("TargetClass") != "SelectedOpponent"
            or move.get("bAlwaysHits") is not False
            or conditions.get("condition.minimize", {}).get("Kind") != "Volatile"
        ):
            _diag(items, "moves", name, "Flags", "effect.incompatible",
                  "Minimized target hit and damage requires a damaging selected-opponent move and Condition.Minimize.")
        effects = move.get("Effects")
        if not isinstance(effects, list) or not effects:
            _diag(items, "moves", name, "Effects", "range.invalid", "At least one effect is required.")
            continue
        for effect_index, effect in enumerate(effects):
            _validate_effect(items, move, effect, effect_index, conditions, item_ids)
        _validate_move_rule_flags(items, move, flags)
        _validate_held_item_operations(items, move, effects)
        orders = [effect.get("Order") for effect in effects if isinstance(effect, dict)]
        if any(not _is_int(order) for order in orders) or orders != sorted(orders) or len(set(orders)) != len(orders):
            _diag(items, "moves", name, "Effects.Order", "effect.order", "Effect orders must be unique and strictly increasing.")
        damage = [effect for effect in effects if isinstance(effect, dict) and effect.get("Kind") == "Damage"]
        if (move.get("Category") == "Status" and damage) or (move.get("Category") in {"Physical", "Special"} and len(damage) != 1):
            _diag(items, "moves", name, "Category", "effect.incompatible", "Damage descriptor count does not match move category.")
        for special, expected_class in (("RegisterTargetRedirection", "Self"), ("RegisterAllyActionPowerModifier", "SelectedAlly")):
            special_effects = [effect for effect in effects if isinstance(effect, dict) and effect.get("Kind") == special]
            if special_effects and (
                len(effects) != 1
                or move.get("Category") != "Status"
                or move.get("Power") != 0
                or move.get("bAlwaysHits") is not True
                or move.get("Accuracy") != 0
                or move.get("TargetClass") != expected_class
                or not _registration_effect_is_canonical(
                    special_effects[0], special
                )
            ):
                _diag(items, "moves", name, f"Effects.{special}", "effect.incompatible", f"{special} move shape is not canonical.")
        multi = [effect for effect in effects if isinstance(effect, dict) and effect.get("Kind") == "MultiHit"]
        charge = [effect for effect in effects if isinstance(effect, dict) and effect.get("Kind") == "Charge"]
        semi = [effect for effect in effects if isinstance(effect, dict) and effect.get("Kind") == "SemiInvulnerability"]
        if len(multi) > 1 or len(charge) > 1 or len(semi) > 1:
            _diag(items, "moves", name, "Effects", "effect.incompatible", "At most one MultiHit, Charge, and SemiInvulnerability descriptor is allowed.")
        if multi and (not damage or not _primary_chance(multi[0]) or multi[0].get("Order", 999) >= damage[0].get("Order", -1) or multi[0].get("Target") != damage[0].get("Target") or move.get("TargetClass") in {"FixedSpreadSet", "FixedOpponentSpreadSet"}):
            _diag(items, "moves", name, "Effects.MultiHit", "effect.incompatible", "MultiHit must precede matching non-spread damage.")
        if charge and (not damage or not _primary_chance(charge[0]) or charge[0].get("Order", 999) >= damage[0].get("Order", -1)):
            _diag(items, "moves", name, "Effects.Charge", "effect.incompatible", "Charge must precede damage.")
        if semi and (not charge or not damage or not _primary_chance(semi[0]) or not charge[0].get("Order", 999) < semi[0].get("Order", -1) < damage[0].get("Order", -1)):
            _diag(items, "moves", name, "Effects.SemiInvulnerability", "effect.incompatible", "SemiInvulnerability must be between charge and damage.")


def _validate_catalog_rows(items: list[Diagnostic], docs: Mapping[str, object], indexes: Mapping[str, Mapping[str, dict[str, Any]]]) -> None:
    ability_ids = set(indexes["abilities"])
    item_ids = set(indexes["items"])
    _validate_species(items, _rows_no_diag(docs.get("species_forms")), ability_ids)
    _validate_natures(items, _rows_no_diag(docs.get("natures")))
    for row in _rows_no_diag(docs.get("items")):
        name = row.get("Name", "unknown")
        _check_enum(items, "items", name, "Kind", row.get("Kind"), ITEM_KINDS)
        _check_bool(items, "items", name, "bCanBeTakenByMove", row.get("bCanBeTakenByMove"))
    for row in _rows_no_diag(docs.get("conditions")):
        _check_enum(items, "conditions", row.get("Name", "unknown"), "Kind", row.get("Kind"), CONDITION_KINDS)
    for row in _rows_no_diag(docs.get("display_names")):
        name = row.get("Name", "unknown")
        if not isinstance(row.get("DisplayName"), str) or not row.get("DisplayName"):
            _diag(items, "display_names", name, "DisplayName", "field.type", "DisplayName must be non-empty text.")
    if set(indexes["display_names"]) != set(indexes["species_forms"]):
        _diag(items, "display_names", "document", "Name", "reference.missing", "Display-name IDs must exactly equal species IDs.")
    _validate_moves(items, _rows_no_diag(docs.get("moves")), indexes["conditions"], item_ids)


def _validate_move_presentations(
    items: list[Diagnostic],
    rows: list[dict[str, Any]],
    move_ids: set[str],
) -> None:
    expected = {
        "move.swift": (
            "Swift",
            "Star-shaped rays are shot at the opposing Pokémon. This attack never misses.",
        ),
        "move.earthquake": (
            "Earthquake",
            "The user sets off an earthquake that strikes every Pokémon around it.",
        ),
        "move.vinewhip": (
            "Vine Whip",
            "The target is struck with slender, whiplike vines to inflict damage.",
        ),
        "move.scratch": (
            "Scratch",
            "Hard, pointed, sharp claws rake the target to inflict damage.",
        ),
        "move.ember": (
            "Ember",
            "The target is attacked with small flames. This may also leave the target with a burn.",
        ),
        "move.dragonclaw": (
            "Dragon Claw",
            "The user slashes the target with huge sharp claws.",
        ),
        "move.flamethrower": (
            "Flamethrower",
            "The target is scorched with an intense blast of fire. This may also leave the target with a burn.",
        ),
        "move.poisonpowder": (
            "Poison Powder",
            "The user scatters a cloud of poisonous dust that poisons the target.",
        ),
        "move.sleeppowder": (
            "Sleep Powder",
            "The user scatters a big cloud of sleep-inducing dust around the target.",
        ),
        "move.doubleedge": (
            "Double-Edge",
            "A reckless, life-risking tackle in which the user rushes the target. This also damages the user quite a lot.",
        ),
        "move.tackle": (
            "Tackle",
            "A physical attack in which the user charges and slams into the target with its whole body.",
        ),
        "move.watergun": (
            "Water Gun",
            "The target is blasted with a forceful shot of water.",
        ),
        "move.bite": (
            "Bite",
            "The target is bitten with viciously sharp fangs. This may also make the target flinch.",
        ),
        "move.waterpulse": (
            "Water Pulse",
            "The user attacks the target with a pulsing blast of water. This may also confuse the target.",
        ),
        "move.leer": (
            "Leer",
            "The user gives opposing Pokémon an intimidating leer that lowers the Defense stat.",
        ),
        "move.aquatail": (
            "Aqua Tail",
            "The user attacks by swinging its tail as if it were a vicious wave in a raging storm.",
        ),
        "move.crunch": (
            "Crunch",
            "The user crunches up the target with sharp fangs. This may also lower the target’s Defense stat.",
        ),
        "move.quickattack": (
            "Quick Attack",
            "The user lunges at the target at a speed that makes it almost invisible. This move always goes first.",
        ),
        "move.confuseray": (
            "Confuse Ray",
            "The target is exposed to a sinister ray that triggers confusion.",
        ),
        "move.nastyplot": (
            "Nasty Plot",
            "The user stimulates its brain by thinking bad thoughts. This sharply raises the user’s Sp. Atk stat.",
        ),
    }
    actual_ids = {
        str(row.get("Name")).casefold()
        for row in rows
        if isinstance(row.get("Name"), str)
    }
    if actual_ids != (
        set(expected) | set(DEX_PART2_DAMAGE_PRESENTATIONS) | set(DEX_PART2_STAT_STAGES)
        | set(DEX_PART2_MAJOR_STATUS_SECONDARY)
        | {move_id.casefold() for move_id in DEX_PART2_ALWAYS_HIT_PRIORITY}
        | {move_id.casefold() for move_id in DEX_PART2_SINGLE_STAT_STAGES}
        | {move_id.casefold() for move_id in DEX_PART2_MINIMIZE_PARALYSIS}
        | {move_id.casefold() for move_id in DEX_PART2_EVASION_SPREAD_STAT_STAGES}
        | {move_id.casefold() for move_id in DEX_PART2_SELF_HEAL}
        | set(DEFINED_MOVE_PRESENTATIONS)
    ):
        _diag(
            items,
            "move_presentations",
            "document",
            "Name",
            "reference.mismatch",
            "Expected the retained Step 5 and approved Part 2 presentation rows.",
        )
    for index, row in enumerate(rows):
        name = row.get("Name", index)
        folded = str(name).casefold()
        if folded not in move_ids:
            _diag(
                items,
                "move_presentations",
                name,
                "Name",
                "reference.missing",
                "Presentation Move is not in the catalog.",
            )
        expected_text = expected.get(folded)
        part2_text = DEX_PART2_DAMAGE_PRESENTATIONS.get(folded)
        stat_text = DEX_PART2_STAT_STAGES.get(folded)
        secondary_text = DEX_PART2_MAJOR_STATUS_SECONDARY.get(folded)
        gap_text = DEFINED_MOVE_PRESENTATIONS.get(folded)
        if gap_text is not None:
            if row.get("DisplayName") != gap_text[0]:
                _diag(items, "move_presentations", name, "DisplayName",
                      "text.mismatch", "DisplayName must equal the approved move name.")
            description = row.get("ShortDescription")
            if not isinstance(description, str) or (
                hashlib.sha256(description.encode("utf-8")).hexdigest() != gap_text[1]
            ):
                _diag(items, "move_presentations", name, "ShortDescription",
                      "text.mismatch", "ShortDescription must equal the pinned source text.")
            continue
        if expected_text is None and part2_text is None and stat_text is None and secondary_text is None:
            continue
        expected_name = expected_text[0] if expected_text is not None else (
            part2_text[0] if part2_text is not None else (
                stat_text[6] if stat_text is not None else secondary_text[8]
            )
        )
        if row.get("DisplayName") != expected_name:
            _diag(
                items,
                "move_presentations",
                name,
                "DisplayName",
                "text.mismatch",
                "DisplayName must equal the owner-approved move name.",
            )
        description = row.get("ShortDescription")
        valid_description = (
            description == expected_text[1] if expected_text is not None
            else isinstance(description, str)
            and hashlib.sha256(description.encode("utf-8")).hexdigest() == (
                part2_text[1] if part2_text is not None else (
                    stat_text[7] if stat_text is not None else secondary_text[9]
                )
            )
        )
        if not valid_description:
            _diag(
                items,
                "move_presentations",
                name,
                "ShortDescription",
                "text.mismatch",
                "ShortDescription must equal the owner-approved text.",
            )

def _validate_dex_part2_stat_stages(items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]) -> None:
    for move_id, (move_type, pp, accuracy, target_class, stat, delta, _, _) in DEX_PART2_STAT_STAGES.items():
        move = indexes["moves"].get(move_id)
        if move is None:
            _diag(items, "moves", move_id, "Name", "reference.missing", "Approved stat-stage move is missing.")
            continue
        self_target = target_class == "Self"
        target = "User" if self_target else (
            "AllResolvedTargets" if target_class == "FixedOpponentSpreadSet" else "ResolvedTarget"
        )
        flags = [] if self_target else (
            ["BlockedByProtect", "BypassesSubstitute"] if move_id == "move.screech"
            else ["BlockedByProtect"]
        )
        expected = {
            "Type": move_type, "Category": "Status", "Power": 0,
            "bAlwaysHits": self_target, "Accuracy": accuracy,
            "bUsesPP": True, "BasePP": pp, "bAllowsPPBoosts": True,
            "Priority": 0, "TargetClass": target_class, "Flags": flags,
        }
        for field, value in expected.items():
            if move.get(field) != value:
                _diag(items, "moves", move_id, field, "source.mismatch", "Move differs from pinned USUM stat-stage facts.")
        effects = move.get("Effects")
        expected_effect = {
            "Order": 0, "Kind": "ModifyStatStage", "Target": target,
            "ConditionId": "None", "ItemId": "None", "HeldItemOperation": "None",
            "Stat": stat, "ChanceNumerator": 1, "ChanceDenominator": 1,
            "MagnitudeNumerator": delta, "MagnitudeDenominator": 1,
            "MinimumCount": 0, "MaximumCount": 0, "DurationTurns": 0,
            "LayerCount": 0, "Flags": [],
        }
        if effects != [expected_effect]:
            _diag(items, "moves", move_id, "Effects", "source.mismatch", "Move must have its exact one-stage effect.")


def _validate_dex_part2_major_status_secondary(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]
) -> None:
    for move_id, (move_type, category, power, pp, accuracy, condition, chance,
                  contact, _, _) in DEX_PART2_MAJOR_STATUS_SECONDARY.items():
        move = indexes["moves"].get(move_id)
        if move is None:
            _diag(items, "moves", move_id, "Name", "reference.missing",
                  "Approved major-status secondary move is missing.")
            continue
        expected = {
            "Type": move_type, "Category": category, "Power": power,
            "bAlwaysHits": False, "Accuracy": accuracy, "bUsesPP": True,
            "BasePP": pp, "bAllowsPPBoosts": True, "Priority": 0,
            "TargetClass": "SelectedOpponent",
            "Flags": ["BlockedByProtect", "MakesContact"] if contact else ["BlockedByProtect"],
        }
        for field, value in expected.items():
            if move.get(field) != value:
                _diag(items, "moves", move_id, field, "source.mismatch",
                      "Move differs from pinned USUM secondary-status facts.")
        neutral = {
            "Target": "ResolvedTarget", "ItemId": "None",
            "HeldItemOperation": "None", "Stat": "None",
            "MagnitudeNumerator": 0, "MagnitudeDenominator": 1,
            "MinimumCount": 0, "MaximumCount": 0,
            "DurationTurns": 0, "LayerCount": 0, "Flags": [],
        }
        damage = {
            "Order": 0, "Kind": "Damage", "ConditionId": "None",
            "ChanceNumerator": 1, "ChanceDenominator": 1, **neutral,
        }
        status = {
            "Order": 1, "Kind": "ApplyCondition", "ConditionId": condition,
            "ChanceNumerator": chance, "ChanceDenominator": 100, **neutral,
        }
        if move.get("Effects") != [damage, status]:
            _diag(items, "moves", move_id, "Effects", "source.mismatch",
                  "Move must damage before its exact major-status chance.")


def _validate_dex_part2_always_hit_priority(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]
) -> None:
    for move_id, (move_type, category, power, pp, always_hits, accuracy,
                  priority, contact, display_name, description_sha256) in DEX_PART2_ALWAYS_HIT_PRIORITY.items():
        key = move_id.casefold()
        move = indexes["moves"].get(key)
        if move is None:
            _diag(items, "moves", move_id, "Name", "reference.missing",
                  "Approved always-hit or priority move is missing.")
        else:
            expected = {
                "Name": move_id, "Type": move_type, "Category": category,
                "Power": power, "bAlwaysHits": always_hits, "Accuracy": accuracy,
                "bUsesPP": True, "BasePP": pp, "bAllowsPPBoosts": True,
                "Priority": priority, "TargetClass": "SelectedOpponent",
                "Flags": ["BlockedByProtect", "MakesContact"] if contact else ["BlockedByProtect"],
            }
            for field, value in expected.items():
                if move.get(field) != value:
                    _diag(items, "moves", move_id, field, "source.mismatch",
                          "Move differs from pinned USUM always-hit or priority facts.")
            damage = {
                "Order": 0, "Kind": "Damage", "Target": "ResolvedTarget",
                "ConditionId": "None", "ItemId": "None", "HeldItemOperation": "None",
                "Stat": "None", "ChanceNumerator": 1, "ChanceDenominator": 1,
                "MagnitudeNumerator": 0, "MagnitudeDenominator": 1,
                "MinimumCount": 0, "MaximumCount": 0, "DurationTurns": 0,
                "LayerCount": 0, "Flags": [],
            }
            if move.get("Effects") != [damage]:
                _diag(items, "moves", move_id, "Effects", "source.mismatch",
                      "Move must have exactly one resolved-target damage effect.")

        presentation = indexes["move_presentations"].get(key)
        if presentation is None:
            _diag(items, "move_presentations", move_id, "Name", "reference.missing",
                  "Approved move presentation is missing.")
            continue
        if presentation.get("Name") != move_id:
            _diag(items, "move_presentations", move_id, "Name", "source.mismatch",
                  "Move presentation must use the approved identifier.")
        if presentation.get("DisplayName") != display_name:
            _diag(items, "move_presentations", move_id, "DisplayName", "text.mismatch",
                  "DisplayName must equal the pinned USUM name.")
        description = presentation.get("ShortDescription")
        if not isinstance(description, str) or hashlib.sha256(description.encode("utf-8")).hexdigest() != description_sha256:
            _diag(items, "move_presentations", move_id, "ShortDescription", "text.mismatch",
                  "ShortDescription must equal the pinned USUM text.")


def _validate_dex_part2_single_stat_stages(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]
) -> None:
    for move_id, (move_type, pp, accuracy, target_class, stat, delta,
                  display_name, description_sha256) in DEX_PART2_SINGLE_STAT_STAGES.items():
        key = move_id.casefold()
        move = indexes["moves"].get(key)
        if move is None:
            _diag(items, "moves", move_id, "Name", "reference.missing",
                  "Approved single-target stat-stage move is missing.")
        else:
            self_target = target_class == "Self"
            expected = {
                "Name": move_id, "Type": move_type, "Category": "Status",
                "Power": 0, "bAlwaysHits": self_target, "Accuracy": accuracy,
                "bUsesPP": True, "BasePP": pp, "bAllowsPPBoosts": True,
                "Priority": 0, "TargetClass": target_class,
                "Flags": [] if self_target else ["BlockedByProtect"],
            }
            for field, value in expected.items():
                if move.get(field) != value:
                    _diag(items, "moves", move_id, field, "source.mismatch",
                          "Move differs from pinned USUM single-target stat-stage facts.")
            effect = {
                "Order": 0, "Kind": "ModifyStatStage",
                "Target": "User" if self_target else "ResolvedTarget",
                "ConditionId": "None", "ItemId": "None", "HeldItemOperation": "None",
                "Stat": stat, "ChanceNumerator": 1, "ChanceDenominator": 1,
                "MagnitudeNumerator": delta, "MagnitudeDenominator": 1,
                "MinimumCount": 0, "MaximumCount": 0, "DurationTurns": 0,
                "LayerCount": 0, "Flags": [],
            }
            if move.get("Effects") != [effect]:
                _diag(items, "moves", move_id, "Effects", "source.mismatch",
                      "Move must have exactly one pinned stat-stage effect.")
        presentation = indexes["move_presentations"].get(key)
        if presentation is None:
            _diag(items, "move_presentations", move_id, "Name", "reference.missing",
                  "Approved move presentation is missing.")
            continue
        if presentation.get("Name") != move_id:
            _diag(items, "move_presentations", move_id, "Name", "source.mismatch",
                  "Move presentation must use the approved identifier.")
        if presentation.get("DisplayName") != display_name:
            _diag(items, "move_presentations", move_id, "DisplayName", "text.mismatch",
                  "DisplayName must equal the pinned USUM name.")
        description = presentation.get("ShortDescription")
        if not isinstance(description, str) or hashlib.sha256(description.encode("utf-8")).hexdigest() != description_sha256:
            _diag(items, "move_presentations", move_id, "ShortDescription", "text.mismatch",
                  "ShortDescription must equal the pinned USUM text.")


def _validate_dex_part2_minimize_paralysis(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]
) -> None:
    condition = indexes["conditions"].get("condition.minimize")
    if condition != {"Name": "Condition.Minimize", "Kind": "Volatile"}:
        _diag(items, "conditions", "Condition.Minimize", "Kind", "source.mismatch",
              "Minimize requires its one persistent volatile condition.")

    def effect(order: int, kind: str, target: str, condition_id: str = "None",
               stat: str = "None", chance: int = 1, magnitude: int = 0,
               flags: list[str] | None = None) -> dict[str, Any]:
        return {
            "Order": order, "Kind": kind, "Target": target,
            "ConditionId": condition_id, "ItemId": "None", "HeldItemOperation": "None",
            "Stat": stat, "ChanceNumerator": chance,
            "ChanceDenominator": 1 if chance == 1 else 100,
            "MagnitudeNumerator": magnitude, "MagnitudeDenominator": 1,
            "MinimumCount": 0, "MaximumCount": 0, "DurationTurns": 0,
            "LayerCount": 0, "Flags": [] if flags is None else flags,
        }

    for move_id, (move_type, category, power, pp, accuracy, contact,
                  display_name, description_sha256) in DEX_PART2_MINIMIZE_PARALYSIS.items():
        minimize = move_id == "Move.Minimize"
        flags = [] if minimize else ["BlockedByProtect"]
        if contact:
            flags.append("MakesContact")
        if move_id == "Move.BodySlam":
            flags.append("MinimizedTargetHitAndDamage")
        chance = 100 if move_id == "Move.ZapCannon" else 30
        expected = {
            "Name": move_id, "Type": move_type, "Category": category,
            "Power": power, "bAlwaysHits": minimize, "Accuracy": accuracy,
            "bUsesPP": True, "BasePP": pp, "bAllowsPPBoosts": True,
            "Priority": 0, "TargetClass": "Self" if minimize else "SelectedOpponent",
            "Flags": flags,
            "Effects": [
                effect(0, "ModifyStatStage", "User", stat="Evasion", magnitude=2),
                effect(1, "ApplyCondition", "User", "Condition.Minimize",
                       flags=["OptionalIfPresent"]),
            ] if minimize else [
                effect(0, "Damage", "ResolvedTarget"),
                effect(1, "ApplyCondition", "ResolvedTarget", "Condition.Paralysis",
                       chance=chance),
            ],
        }
        if indexes["moves"].get(move_id.casefold()) != expected:
            _diag(items, "moves", move_id, "document", "source.mismatch",
                  "Move differs from the approved Batch 6 facts or effect order.")
        presentation = indexes["move_presentations"].get(move_id.casefold())
        if presentation is None or presentation.get("Name") != move_id or presentation.get("DisplayName") != display_name:
            _diag(items, "move_presentations", move_id, "DisplayName", "source.mismatch",
                  "Pinned USUM move presentation is missing or renamed.")
        description = presentation.get("ShortDescription") if presentation else None
        if not isinstance(description, str) or hashlib.sha256(description.encode("utf-8")).hexdigest() != description_sha256:
            _diag(items, "move_presentations", move_id, "ShortDescription", "text.mismatch",
                  "Pinned USUM description bytes differ.")


def _validate_dex_part2_evasion_spread_stat_stages(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]
) -> None:
    for move_id, (pp, always_hits, accuracy, target_class, flags, effect_target,
                  stat, delta, display_name, description_sha256) in DEX_PART2_EVASION_SPREAD_STAT_STAGES.items():
        move = indexes["moves"].get(move_id.casefold())
        expected = {
            "Name": move_id, "Type": "Normal", "Category": "Status",
            "Power": 0, "bAlwaysHits": always_hits, "Accuracy": accuracy,
            "bUsesPP": True, "BasePP": pp, "bAllowsPPBoosts": True,
            "Priority": 0, "TargetClass": target_class, "Flags": flags,
            "Effects": [{
                "Order": 0, "Kind": "ModifyStatStage", "Target": effect_target,
                "ConditionId": "None", "ItemId": "None", "HeldItemOperation": "None",
                "Stat": stat, "ChanceNumerator": 1, "ChanceDenominator": 1,
                "MagnitudeNumerator": delta, "MagnitudeDenominator": 1,
                "MinimumCount": 0, "MaximumCount": 0, "DurationTurns": 0,
                "LayerCount": 0, "Flags": [],
            }],
        }
        if move is None:
            _diag(items, "moves", move_id, "Name", "reference.missing",
                  "Approved Batch 7 move is missing.")
        else:
            for field, value in expected.items():
                if move.get(field) != value:
                    _diag(items, "moves", move_id, field, "source.mismatch",
                          "Move differs from approved Batch 7 facts.")
        presentation = indexes["move_presentations"].get(move_id.casefold())
        if presentation is None:
            _diag(items, "move_presentations", move_id, "Name", "reference.missing",
                  "Approved Batch 7 presentation is missing.")
            continue
        if presentation.get("Name") != move_id:
            _diag(items, "move_presentations", move_id, "Name", "source.mismatch",
                  "Presentation must use the approved identifier.")
        if presentation.get("DisplayName") != display_name:
            _diag(items, "move_presentations", move_id, "DisplayName", "text.mismatch",
                  "DisplayName must equal the pinned USUM name.")
        description = presentation.get("ShortDescription")
        if not isinstance(description, str) or hashlib.sha256(description.encode("utf-8")).hexdigest() != description_sha256:
            _diag(items, "move_presentations", move_id, "ShortDescription", "text.mismatch",
                  "ShortDescription bytes differ from the approved pin.")


def _validate_dex_part2_self_heal(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]]
) -> None:
    for move_id, (display_name, description_sha256) in DEX_PART2_SELF_HEAL.items():
        expected = {
            "Name": move_id, "Type": "Normal", "Category": "Status",
            "Power": 0, "bAlwaysHits": True, "Accuracy": 0,
            "bUsesPP": True, "BasePP": 10, "bAllowsPPBoosts": True,
            "Priority": 0, "TargetClass": "Self", "Flags": [],
            "Effects": [{
                "Order": 0, "Kind": "Heal", "Target": "User",
                "ConditionId": "None", "ItemId": "None", "HeldItemOperation": "None",
                "Stat": "None", "ChanceNumerator": 1, "ChanceDenominator": 1,
                "MagnitudeNumerator": 1, "MagnitudeDenominator": 2,
                "MinimumCount": 0, "MaximumCount": 0, "DurationTurns": 0,
                "LayerCount": 0, "Flags": ["MinimumOne"],
            }],
        }
        move = indexes["moves"].get(move_id.casefold())
        if move != expected:
            _diag(items, "moves", move_id, "document", "source.mismatch",
                  "Move differs from the approved Batch 8 self-heal descriptor.")
        presentation = indexes["move_presentations"].get(move_id.casefold())
        if presentation is None or presentation.get("Name") != move_id or presentation.get("DisplayName") != display_name:
            _diag(items, "move_presentations", move_id, "DisplayName", "text.mismatch",
                  "Approved Batch 8 presentation is missing or renamed.")
        description = presentation.get("ShortDescription") if presentation else None
        if not isinstance(description, str) or hashlib.sha256(description.encode("utf-8")).hexdigest() != description_sha256:
            _diag(items, "move_presentations", move_id, "ShortDescription", "text.mismatch",
                  "Pinned USUM description bytes differ.")


def _validate_single_battle_exclusions(
    items: list[Diagnostic], indexes: Mapping[str, Mapping[str, dict[str, Any]]],
    learnsets: list[dict[str, Any]],
) -> None:
    exclusions = indexes["single_battle_move_exclusions"]
    if set(exclusions) != {"move.allyswitch"}:
        _diag(items, "single_battle_move_exclusions", "document", "Name", "reference.mismatch", "Only the approved Ally Switch exclusion is supported.")
    learned: set[str] = set()
    ally_switch_species: set[str] = set()
    for row in learnsets:
        if not isinstance(row, dict):
            continue
        for family in ("LevelUpMoves", "EvolutionMoves"):
            entries = row.get(family)
            if isinstance(entries, list):
                for entry in entries:
                    if isinstance(entry, dict):
                        move_id = str(entry.get("MoveId")).casefold()
                        learned.add(move_id)
                        if move_id == "move.allyswitch":
                            ally_switch_species.add(str(row.get("SpeciesFormId")).casefold())
    if not {"species.kadabra", "species.alakazam"} <= ally_switch_species:
        _diag(items, "single_battle_move_exclusions", "Move.AllySwitch", "Name",
              "reference.missing", "Ally Switch must be acquired by the in-range Kadabra and Alakazam learnsets.")
    for move_id, row in exclusions.items():
        if row.get("Reason") != ALLY_SWITCH_EXCLUSION_REASON or move_id != "move.allyswitch":
            _diag(items, "single_battle_move_exclusions", move_id, "Reason", "source.mismatch", "Exclusion reason must match the approved Single Battle explanation.")
        if move_id not in learned:
            _diag(items, "single_battle_move_exclusions", move_id, "Name", "reference.missing", "Excluded move is not in the USUM learnsets.")
        if move_id in indexes["moves"] or move_id in indexes["move_presentations"]:
            _diag(items, "single_battle_move_exclusions", move_id, "Name", "reference.conflict", "Excluded move must not be executable or presented.")


def _validate_item_presentations(
    items: list[Diagnostic],
    rows: list[dict[str, Any]],
    item_ids: set[str],
) -> None:
    expected_rows = (
        {
            "Name": "Item.HyperPotion",
            "Category": "Medicine",
            "DisplayName": "Hyper Potion",
            "Description": "Restores a Pokémon's HP by 120 points",
        },
        {
            "Name": "Item.FullHeal",
            "Category": "Medicine",
            "DisplayName": "Full Heal",
            "Description": "Cures a Pokémon's major status condition and confusion",
        },
        {
            "Name": "Item.Revive",
            "Category": "Medicine",
            "DisplayName": "Revive",
            "Description": "Revives a fainted Pokémon with half of its maximum HP",
        },
    )
    if len(rows) != len(expected_rows):
        _diag(items, "item_presentations", "document", "Name", "count.mismatch", "Expected exactly the three supported Medicine presentation rows.")
        return
    for row, expected in zip(rows, expected_rows):
        name = row.get("Name", "unknown")
        if str(name).casefold() not in item_ids:
            _diag(items, "item_presentations", name, "Name", "reference.missing", "Presentation Item is not in the catalog.")
        for field, value in expected.items():
            if row.get(field) != value:
                _diag(items, "item_presentations", name, field, "text.mismatch", f"Expected {field} to equal the approved Medicine value.")


def _rows_no_diag(value: object) -> list[dict[str, Any]]:
    return [row for row in value if isinstance(row, dict)] if isinstance(value, list) else []


def _validate_type_chart(items: list[Diagnostic], rows: list[dict[str, Any]]) -> None:
    attacking = [row.get("Name") for row in rows]
    if set(attacking) != set(TYPES) or len(attacking) != len(set(attacking)):
        _diag(items, "type_chart", "document", "Name", "count.mismatch", "Attacking types must be the exact modern 18-type set.")
    pair_count = 0
    for index, row in enumerate(rows):
        name = row.get("Name", index)
        _check_enum(items, "type_chart", name, "Name", name, set(TYPES))
        entries = row.get("Entries")
        if not isinstance(entries, list):
            _diag(items, "type_chart", name, "Entries", "field.type", "Expected an array.")
            continue
        pair_count += len(entries)
        defending: list[object] = []
        for entry_index, entry in enumerate(entries):
            field = f"Entries[{entry_index}]"
            if not _check_fields(items, "type_chart", name, entry, {"DefendingType", "Numerator", "Denominator"}, field):
                if not isinstance(entry, dict):
                    continue
            assert isinstance(entry, dict)
            defending.append(entry.get("DefendingType"))
            _check_enum(items, "type_chart", name, f"{field}.DefendingType", entry.get("DefendingType"), set(TYPES))
            numerator = entry.get("Numerator")
            denominator = entry.get("Denominator")
            if not _is_int(numerator) or not _is_int(denominator):
                _diag(items, "type_chart", name, field, "field.type", "Effectiveness ratio must use integers.")
            elif (numerator, denominator) not in {(0, 1), (1, 2), (1, 1), (2, 1)}:
                _diag(items, "type_chart", name, field, "range.invalid", "Effectiveness must be 0, 1/2, 1, or 2.")
        if set(defending) != set(TYPES) or len(defending) != len(set(defending)):
            _diag(items, "type_chart", name, "Entries", "count.mismatch", "Defending entries must be the exact 18-type set.")
    if pair_count != 324:
        _diag(items, "type_chart", "document", "Entries", "count.mismatch", f"Expected exactly 324 type pairs, got {pair_count}.")


def _validate_learnsets(
    items: list[Diagnostic], rows: list[dict[str, Any]], species_ids: set[str],
) -> None:
    """Validate acquisition facts without requiring future move definitions."""
    seen: set[str] = set()
    counts = {"LevelUpMoves": 0, "EvolutionMoves": 0}
    for index, row in enumerate(rows):
        name = row.get("Name", index)
        species = row.get("SpeciesFormId")
        if _check_id(items, "move_learnsets", name, "SpeciesFormId", species, "Species."):
            folded = species.casefold()
            if folded not in species_ids:
                _diag(items, "move_learnsets", name, "SpeciesFormId", "reference.missing", "Species is not in the retained catalog.")
            if folded in seen:
                _diag(items, "move_learnsets", name, "SpeciesFormId", "identity.duplicate", "A species may have only one USUM learnset.")
            seen.add(folded)
            if name != f"Learnset.{species[len('Species.'):]}.USUM":
                _diag(items, "move_learnsets", name, "Name", "identity.invalid", "Name must match Learnset.<species suffix>.USUM.")
        if row.get("RulesetId") != "Ruleset.USUM":
            _diag(items, "move_learnsets", name, "RulesetId", "ruleset.mismatch", "Only Ruleset.USUM is accepted.")
        for family in counts:
            entries = row.get(family)
            if not isinstance(entries, list):
                _diag(items, "move_learnsets", name, family, "field.type", "Expected an acquisition array.")
                continue
            counts[family] += len(entries)
            previous_level = 1
            fields = {"Order", "MoveId", "Level"} if family == "LevelUpMoves" else {"Order", "MoveId"}
            for entry_index, entry in enumerate(entries):
                field = f"{family}[{entry_index}]"
                if not _check_fields(items, "move_learnsets", name, entry, fields, field):
                    if not isinstance(entry, dict):
                        continue
                order = entry.get("Order")
                if not _is_int(order) or order != entry_index:
                    _diag(items, "move_learnsets", name, f"{field}.Order", "order.invalid", "Order must be contiguous from zero in authored array order.")
                _check_id(items, "move_learnsets", name, f"{field}.MoveId", entry.get("MoveId"), "Move.")
                if family == "LevelUpMoves":
                    level = entry.get("Level")
                    if _check_int(items, "move_learnsets", name, f"{field}.Level", level, 1, 100):
                        if level < previous_level:
                            _diag(items, "move_learnsets", name, f"{field}.Level", "order.invalid", "Level-up entries must have nondecreasing levels.")
                        previous_level = level
    if seen != species_ids:
        _diag(items, "move_learnsets", "document", "SpeciesFormId", "reference.mismatch", "Learnsets must cover exactly the 153 retained species.")
    for family, expected in (("LevelUpMoves", 2380), ("EvolutionMoves", 40)):
        if counts[family] != expected:
            _diag(items, "move_learnsets", "document", family, "count.mismatch", f"Expected exactly {expected} acquisition facts.")


def _scenario_fields() -> set[str]:
    return {"Name", "SpeciesForms", "Natures", "Moves", "Abilities", "Items", "Conditions", "TypeChart", "DisplayNames", "MovePresentations", "ItemPresentations", "StruggleDisplayName", "StruggleShortDescription", "Seed", "BattleId", "LocalTrainerId", "SettingsSnapshotId", "SettingsSchemaVersion", "CatalogSnapshotId", "CatalogSchemaVersion", "EncounterKind", "Format", "PartySlotsRemaining", "StorageSlotsRemaining", "Policies", "Trainers", "PartyEntries", "StartingActive", "ObedienceInputs"}


def _validate_scenario(items: list[Diagnostic], rows: list[dict[str, Any]], indexes: Mapping[str, Mapping[str, dict[str, Any]]]) -> None:
    if not rows:
        return
    row = rows[0]
    name = row.get("Name", 0)
    _check_fields(items, "runtime_scenario", name, row, _scenario_fields())
    expected_paths = {
        "SpeciesForms": "/Game/Data/Battle/Initial/DT_InitialBattleSpeciesForms.DT_InitialBattleSpeciesForms",
        "Natures": "/Game/Data/Battle/Initial/DT_InitialBattleNatures.DT_InitialBattleNatures",
        "Moves": "/Game/Data/Battle/Initial/DT_InitialBattleMoves.DT_InitialBattleMoves",
        "Abilities": "/Game/Data/Battle/Initial/DT_InitialBattleAbilities.DT_InitialBattleAbilities",
        "Items": "/Game/Data/Battle/Initial/DT_InitialBattleItems.DT_InitialBattleItems",
        "Conditions": "/Game/Data/Battle/Initial/DT_InitialBattleConditions.DT_InitialBattleConditions",
        "TypeChart": "/Game/Data/Battle/Initial/DT_InitialBattleTypeChart.DT_InitialBattleTypeChart",
        "DisplayNames": "/Game/Data/Battle/Initial/DT_InitialBattleDisplayNames.DT_InitialBattleDisplayNames",
        "MovePresentations": "/Game/Data/Battle/Initial/DT_InitialBattleMovePresentations.DT_InitialBattleMovePresentations",
        "ItemPresentations": "/Game/Data/Battle/Initial/DT_InitialBattleItemPresentations.DT_InitialBattleItemPresentations",
    }
    for field, expected in expected_paths.items():
        if row.get(field) != expected:
            _diag(items, "runtime_scenario", name, field, "reference.invalid_asset", f"Expected '{expected}'.")
    expected_struggle = {
        "StruggleDisplayName": "Struggle",
        "StruggleShortDescription": "This attack is used in desperation only if the user has no PP. It also damages the user a little.",
    }
    for field, expected in expected_struggle.items():
        if row.get(field) != expected:
            _diag(
                items,
                "runtime_scenario",
                name,
                field,
                "text.mismatch",
                "Expected the owner-approved Struggle text.",
            )
    for field in ("Seed", "BattleId", "LocalTrainerId"):
        value = row.get(field)
        if not isinstance(value, str) or not value.isdecimal() or int(value) <= 0:
            _diag(items, "runtime_scenario", name, field, "range.invalid", "Expected a positive decimal identity string.")
    for field, prefix in (("SettingsSnapshotId", "Settings."), ("CatalogSnapshotId", "Catalog.")):
        _check_id(items, "runtime_scenario", name, field, row.get(field), prefix)
    for field in ("SettingsSchemaVersion", "CatalogSchemaVersion"):
        _check_int(items, "runtime_scenario", name, field, row.get(field), 1, 2_147_483_647)
    _check_enum(items, "runtime_scenario", name, "EncounterKind", row.get("EncounterKind"), {"Wild", "Trainer", "Rival", "BossGym", "TutorialScripted"})
    _check_enum(items, "runtime_scenario", name, "Format", row.get("Format"), {"Single", "Double", "PartnerDouble"})
    _check_int(items, "runtime_scenario", name, "PartySlotsRemaining", row.get("PartySlotsRemaining"), 0, 6)
    _check_int(items, "runtime_scenario", name, "StorageSlotsRemaining", row.get("StorageSlotsRemaining"), 0, 2_147_483_647)
    if row.get("EncounterKind") != "Trainer" or row.get("Format") != "Single":
        _diag(items, "runtime_scenario", name, "EncounterKind", "scenario.mismatch", "Step 4 requires the approved Trainer Single scenario.")
    policies = row.get("Policies")
    if _check_fields(items, "runtime_scenario", name, policies, {"bRunAllowed", "bCaptureAllowed", "bBagAllowed", "bShiftPromptEligible", "WildFleeMode", "WildFleeNumerator", "WildFleeDenominator"}, "Policies"):
        assert isinstance(policies, dict)
        for field in ("bRunAllowed", "bCaptureAllowed", "bBagAllowed", "bShiftPromptEligible"):
            _check_bool(items, "runtime_scenario", name, f"Policies.{field}", policies.get(field))
        _check_enum(items, "runtime_scenario", name, "Policies.WildFleeMode", policies.get("WildFleeMode"), {"Disabled", "Never", "Always", "Chance"})
        _check_int(items, "runtime_scenario", name, "Policies.WildFleeNumerator", policies.get("WildFleeNumerator"), 0, 2_147_483_647)
        _check_int(items, "runtime_scenario", name, "Policies.WildFleeDenominator", policies.get("WildFleeDenominator"), 0, 2_147_483_647)
        if policies.get("WildFleeMode") == "Chance" and (not _is_int(policies.get("WildFleeDenominator")) or policies["WildFleeDenominator"] <= 0 or policies.get("WildFleeNumerator", 0) > policies["WildFleeDenominator"]):
            _diag(items, "runtime_scenario", name, "Policies.WildFlee", "range.invalid", "Chance mode requires 0 <= numerator <= positive denominator.")
        expected_step4_policies = {
            "bRunAllowed": False,
            "bCaptureAllowed": False,
            "bBagAllowed": True,
            "bShiftPromptEligible": False,
            "WildFleeMode": "Disabled",
            "WildFleeNumerator": 0,
            "WildFleeDenominator": 0,
        }
        if policies != expected_step4_policies:
            _diag(items, "runtime_scenario", name, "Policies", "scenario.mismatch", "Step 4 policies must keep Run, capture, Shift prompts, and wild fleeing disabled.")
    trainer_fields = {"TrainerId", "Side", "Role", "Controller", "SelectorProfileId", "Bag"}
    bag_fields = {"ItemId", "Count"}
    party_fields = {"TrainerId", "BattlerId", "SourcePokemonId", "PartySlotIndex", "SpeciesFormId", "Level", "NatureId", "IndividualValues", "EffortValues", "bEgg", "AbilityId", "OriginalHeldItemId", "CurrentHeldItemId", "Moves"}
    stat_fields = {"HP", "Attack", "Defense", "SpecialAttack", "SpecialDefense", "Speed"}
    move_fields = {"SlotIndex", "MoveId", "PPUps"}
    trainers = row.get("Trainers")
    trainer_ids: set[str] = set()
    if not isinstance(trainers, list) or not trainers:
        _diag(items, "runtime_scenario", name, "Trainers", "range.invalid", "At least one Trainer is required.")
    else:
        for index, trainer in enumerate(trainers):
            key = f"Trainers[{index}]"
            if not _check_fields(items, "runtime_scenario", name, trainer, trainer_fields, key):
                if not isinstance(trainer, dict):
                    continue
            assert isinstance(trainer, dict)
            trainer_id = trainer.get("TrainerId")
            if not isinstance(trainer_id, str) or not trainer_id.isdecimal() or int(trainer_id) <= 0:
                _diag(items, "runtime_scenario", name, f"{key}.TrainerId", "identity.invalid", "Expected a positive decimal Trainer ID.")
            elif trainer_id in trainer_ids:
                _diag(items, "runtime_scenario", name, f"{key}.TrainerId", "identity.duplicate", "Trainer ID is duplicated.")
            trainer_ids.add(str(trainer_id))
            _check_enum(items, "runtime_scenario", name, f"{key}.Side", trainer.get("Side"), {"Player", "Opponent"})
            _check_enum(items, "runtime_scenario", name, f"{key}.Role", trainer.get("Role"), {"Player", "Partner", "Opponent"})
            _check_enum(items, "runtime_scenario", name, f"{key}.Controller", trainer.get("Controller"), {"Human", "PartnerAI", "EnemyAI", "Scripted"})
            _check_id(items, "runtime_scenario", name, f"{key}.SelectorProfileId", trainer.get("SelectorProfileId"), "Selector.")
            bag = trainer.get("Bag")
            if not isinstance(bag, list):
                _diag(items, "runtime_scenario", name, f"{key}.Bag", "field.type", "Expected an array.")
            else:
                for bag_index, entry in enumerate(bag):
                    entry_field = f"{key}.Bag[{bag_index}]"
                    if _check_fields(items, "runtime_scenario", name, entry, bag_fields, entry_field):
                        assert isinstance(entry, dict)
                        if _check_id(items, "runtime_scenario", name, f"{entry_field}.ItemId", entry.get("ItemId"), "Item.") and str(entry.get("ItemId")).casefold() not in indexes["items"]:
                            _diag(items, "runtime_scenario", name, f"{entry_field}.ItemId", "reference.missing", "Bag Item is not in the catalog.")
                        _check_int(items, "runtime_scenario", name, f"{entry_field}.Count", entry.get("Count"), 1, 2_147_483_647)
        player_trainers = [
            trainer
            for trainer in trainers
            if isinstance(trainer, dict) and trainer.get("Role") == "Player"
        ]
        expected_player_bag = [
            {"ItemId": "Item.HyperPotion", "Count": 1},
            {"ItemId": "Item.FullHeal", "Count": 1},
            {"ItemId": "Item.Revive", "Count": 1},
        ]
        if len(player_trainers) != 1 or player_trainers[0].get("Bag") != expected_player_bag:
            _diag(
                items,
                "runtime_scenario",
                name,
                "Trainers.Player.Bag",
                "loadout.mismatch",
                "Expected the playable player Bag to contain one each of Hyper Potion, Full Heal, and Revive.",
            )
    party = row.get("PartyEntries")
    battler_ids: set[str] = set()
    expected_loadouts = {
        "11": ((0, "Move.Scratch", 0), (1, "Move.Ember", 0), (2, "Move.DragonClaw", 0), (3, "Move.Flamethrower", 0)),
        "12": ((0, "Move.VineWhip", 0), (1, "Move.PoisonPowder", 0), (2, "Move.SleepPowder", 0), (3, "Move.DoubleEdge", 0)),
        "13": ((0, "Move.Tackle", 0), (1, "Move.WaterGun", 0), (2, "Move.Bite", 0), (3, "Move.WaterPulse", 0)),
        "21": ((0, "Move.VineWhip", 0), (1, "Move.PoisonPowder", 0), (2, "Move.SleepPowder", 0), (3, "Move.DoubleEdge", 0)),
        "22": ((0, "Move.Bite", 0), (1, "Move.Leer", 0), (2, "Move.AquaTail", 0), (3, "Move.Crunch", 0)),
        "23": ((0, "Move.QuickAttack", 0), (1, "Move.Flamethrower", 0), (2, "Move.ConfuseRay", 0), (3, "Move.NastyPlot", 0)),
    }
    learned_moves = {
        str(learnset.get("SpeciesFormId")).casefold(): {
            str(move.get("MoveId")).casefold()
            for family in ("LevelUpMoves", "EvolutionMoves")
            for move in _rows_no_diag(learnset.get(family))
        }
        for learnset in indexes["move_learnsets"].values()
    }
    if not isinstance(party, list) or not party:
        _diag(items, "runtime_scenario", name, "PartyEntries", "range.invalid", "At least one party entry is required.")
    else:
        for index, entry in enumerate(party):
            key = f"PartyEntries[{index}]"
            if not _check_fields(items, "runtime_scenario", name, entry, party_fields, key):
                if not isinstance(entry, dict):
                    continue
            assert isinstance(entry, dict)
            for field in ("TrainerId", "BattlerId", "SourcePokemonId"):
                value = entry.get(field)
                if not isinstance(value, str) or not value.isdecimal() or int(value) <= 0:
                    _diag(items, "runtime_scenario", name, f"{key}.{field}", "identity.invalid", "Expected a positive decimal identity string.")
            if str(entry.get("TrainerId")) not in trainer_ids:
                _diag(items, "runtime_scenario", name, f"{key}.TrainerId", "reference.missing", "Party Trainer is not declared.")
            battler_id = str(entry.get("BattlerId"))
            if battler_id in battler_ids:
                _diag(items, "runtime_scenario", name, f"{key}.BattlerId", "identity.duplicate", "Battler ID is duplicated.")
            battler_ids.add(battler_id)
            for field, family, prefix in (("SpeciesFormId", "species_forms", "Species."), ("NatureId", "natures", "Nature."), ("AbilityId", "abilities", "Ability.")):
                value = entry.get(field)
                if _check_id(items, "runtime_scenario", name, f"{key}.{field}", value, prefix) and str(value).casefold() not in indexes[family]:
                    _diag(items, "runtime_scenario", name, f"{key}.{field}", "reference.missing", f"Referenced {family} row is missing.")
            species = indexes["species_forms"].get(str(entry.get("SpeciesFormId")).casefold())
            if species and str(entry.get("AbilityId")).casefold() not in {str(value).casefold() for value in species.get("AbilityIds", [])}:
                _diag(items, "runtime_scenario", name, f"{key}.AbilityId", "reference.missing", "Ability is not an allowed species choice.")
            for field in ("OriginalHeldItemId", "CurrentHeldItemId"):
                value = entry.get(field)
                if _check_id(items, "runtime_scenario", name, f"{key}.{field}", value, "Item.", allow_none=True) and value != "None" and str(value).casefold() not in indexes["items"]:
                    _diag(items, "runtime_scenario", name, f"{key}.{field}", "reference.missing", "Held Item is not in the catalog.")
            _check_int(items, "runtime_scenario", name, f"{key}.PartySlotIndex", entry.get("PartySlotIndex"), 0, 5)
            _check_int(items, "runtime_scenario", name, f"{key}.Level", entry.get("Level"), 1, 100)
            _check_bool(items, "runtime_scenario", name, f"{key}.bEgg", entry.get("bEgg"))
            for stat_block, maximum in (("IndividualValues", 31), ("EffortValues", 252)):
                values = entry.get(stat_block)
                if _check_fields(items, "runtime_scenario", name, values, stat_fields, f"{key}.{stat_block}"):
                    assert isinstance(values, dict)
                    for stat in stat_fields:
                        _check_int(items, "runtime_scenario", name, f"{key}.{stat_block}.{stat}", values.get(stat), 0, maximum)
            moves = entry.get("Moves")
            if not isinstance(moves, list) or not 1 <= len(moves) <= 4:
                _diag(items, "runtime_scenario", name, f"{key}.Moves", "range.invalid", "Expected one through four moves.")
            else:
                slots: set[int] = set()
                assigned_move_ids: set[str] = set()
                for move_index, move in enumerate(moves):
                    move_field = f"{key}.Moves[{move_index}]"
                    if _check_fields(items, "runtime_scenario", name, move, move_fields, move_field):
                        assert isinstance(move, dict)
                        slot = move.get("SlotIndex")
                        _check_int(items, "runtime_scenario", name, f"{move_field}.SlotIndex", slot, 0, 3)
                        if _is_int(slot) and slot in slots:
                            _diag(items, "runtime_scenario", name, f"{move_field}.SlotIndex", "identity.duplicate", "Move slot is duplicated.")
                        slots.add(slot) if _is_int(slot) else None
                        move_id = move.get("MoveId")
                        if _check_id(items, "runtime_scenario", name, f"{move_field}.MoveId", move_id, "Move.") and str(move_id).casefold() not in indexes["moves"]:
                            _diag(items, "runtime_scenario", name, f"{move_field}.MoveId", "reference.missing", "Move is not in the catalog.")
                        folded_move_id = str(move_id).casefold()
                        if folded_move_id not in learned_moves.get(str(entry.get("SpeciesFormId")).casefold(), set()):
                            _diag(items, "runtime_scenario", name, f"{move_field}.MoveId", "learnset.missing", "Assigned Move is absent from this species' USUM acquisition facts.")
                        if folded_move_id in assigned_move_ids:
                            _diag(items, "runtime_scenario", name, f"{move_field}.MoveId", "identity.duplicate", "Move is assigned more than once to this Pokémon.")
                        assigned_move_ids.add(folded_move_id)
                        if folded_move_id not in indexes["move_presentations"]:
                            _diag(items, "runtime_scenario", name, f"{move_field}.MoveId", "reference.missing", "Assigned Move has no presentation row.")
                        _check_int(items, "runtime_scenario", name, f"{move_field}.PPUps", move.get("PPUps"), 0, 3)
                expected_loadout = expected_loadouts.get(battler_id)
                if expected_loadout is not None:
                    actual_loadout = tuple(
                        (move.get("SlotIndex"), move.get("MoveId"), move.get("PPUps"))
                        for move in moves
                        if isinstance(move, dict)
                    )
                    if actual_loadout != expected_loadout:
                        _diag(
                            items,
                            "runtime_scenario",
                            name,
                            f"{key}.Moves",
                            "loadout.mismatch",
                            "Move assignments must match this battler's approved Step 5 loadout.",
                        )
        expected_party = (
            ("1", "11", 0, "Species.Charizard", "Ability.Blaze"),
            ("1", "12", 1, "Species.Venusaur", "Ability.Overgrow"),
            ("1", "13", 2, "Species.Blastoise", "Ability.Torrent"),
            ("2", "21", 0, "Species.Venusaur", "Ability.Overgrow"),
            ("2", "22", 1, "Species.Gyarados", "Ability.Intimidate"),
            ("2", "23", 2, "Species.Ninetales", "Ability.FlashFire"),
        )
        actual_party = tuple(
            (
                str(entry.get("TrainerId")),
                str(entry.get("BattlerId")),
                entry.get("PartySlotIndex"),
                entry.get("SpeciesFormId"),
                entry.get("AbilityId"),
            )
            for entry in party
            if isinstance(entry, dict)
        )
        zero_stats = {stat: 0 for stat in stat_fields}
        if actual_party != expected_party or any(
            entry.get("Level") != 50
            or entry.get("NatureId") != "Nature.Hardy"
            or entry.get("IndividualValues") != zero_stats
            or entry.get("EffortValues") != zero_stats
            for entry in party
            if isinstance(entry, dict)
        ):
            _diag(items, "runtime_scenario", name, "PartyEntries", "scenario.mismatch", "Step 4 requires the exact six level-50 Hardy zero-IV zero-EV party entries.")
    active = row.get("StartingActive")
    if not isinstance(active, list) or not active:
        _diag(items, "runtime_scenario", name, "StartingActive", "range.invalid", "Starting-active assignments are required.")
    else:
        for index, assignment in enumerate(active):
            key = f"StartingActive[{index}]"
            if _check_fields(items, "runtime_scenario", name, assignment, {"Side", "Position", "TrainerId", "BattlerId"}, key):
                assert isinstance(assignment, dict)
                _check_enum(items, "runtime_scenario", name, f"{key}.Side", assignment.get("Side"), {"Player", "Opponent"})
                _check_enum(items, "runtime_scenario", name, f"{key}.Position", assignment.get("Position"), {"Left", "Right"})
                if str(assignment.get("TrainerId")) not in trainer_ids:
                    _diag(items, "runtime_scenario", name, f"{key}.TrainerId", "reference.missing", "Active Trainer is not declared.")
                if str(assignment.get("BattlerId")) not in battler_ids:
                    _diag(items, "runtime_scenario", name, f"{key}.BattlerId", "reference.missing", "Active Battler is not declared.")
    obedience = row.get("ObedienceInputs")
    if not isinstance(obedience, list):
        _diag(items, "runtime_scenario", name, "ObedienceInputs", "field.type", "Expected an array.")
    else:
        for index, entry in enumerate(obedience):
            key = f"ObedienceInputs[{index}]"
            if _check_fields(items, "runtime_scenario", name, entry, {"BattlerId", "bSubjectToPlayerCap", "ReferenceLevel", "BadgeCount"}, key):
                assert isinstance(entry, dict)
                if str(entry.get("BattlerId")) not in battler_ids:
                    _diag(items, "runtime_scenario", name, f"{key}.BattlerId", "reference.missing", "Obedience Battler is not declared.")
                _check_bool(items, "runtime_scenario", name, f"{key}.bSubjectToPlayerCap", entry.get("bSubjectToPlayerCap"))
                _check_int(items, "runtime_scenario", name, f"{key}.ReferenceLevel", entry.get("ReferenceLevel"), 1, 100)
                _check_int(items, "runtime_scenario", name, f"{key}.BadgeCount", entry.get("BadgeCount"), 0, 8)
        expected_obedience = [
            {"BattlerId": battler_id, "bSubjectToPlayerCap": False, "ReferenceLevel": 50, "BadgeCount": 8}
            for battler_id in ("11", "12", "13")
        ]
        if obedience != expected_obedience:
            _diag(items, "runtime_scenario", name, "ObedienceInputs", "scenario.mismatch", "Step 4 requires exact local obedience inputs for all three player battlers.")


def validate_documents(
    documents: Mapping[str, object],
    raw_documents: Mapping[str, bytes],
    import_families: Sequence[str] = MUTABLE_FAMILIES,
    *,
    accepted_hashes: Mapping[str, str] = ACCEPTED_SOURCE_HASHES,
    pinned_manifest_sha256: str = ACCEPTED_PINNED_MANIFEST_SHA256,
) -> ValidationResult:
    """Validate a complete in-memory bundle without changing any caller input."""
    docs = copy.deepcopy(dict(documents))
    raws = dict(raw_documents)
    items = list(validate_import_allowlist(import_families))
    for family in SOURCE_FILES:
        if family not in docs:
            _diag(items, family, "document", "document", "document.missing", "Source document is missing.")
        if family not in raws:
            _diag(items, family, "document", "document", "hash.input_missing", "Raw source bytes are missing.")
    hashes = {family: hashlib.sha256(raw).hexdigest().upper() for family, raw in raws.items() if isinstance(raw, bytes)}
    for family, expected in accepted_hashes.items():
        if hashes.get(family) != expected.upper():
            _diag(items, family, "document", "sha256", "hash.mismatch", f"Expected accepted SHA-256 {expected.upper()}, got {hashes.get(family, 'missing')}.")
    if pinned_manifest_sha256.upper() != ACCEPTED_PINNED_MANIFEST_SHA256:
        _diag(items, "manifest", "pinned", "sha256", "manifest.mismatch", f"Expected pinned manifest SHA-256 {ACCEPTED_PINNED_MANIFEST_SHA256}.")
    indexes = _validate_simple_families(items, docs)
    _validate_catalog_rows(items, docs, indexes)
    _validate_move_presentations(
        items,
        _rows_no_diag(docs.get("move_presentations")),
        set(indexes["moves"]),
    )
    _validate_dex_part2_stat_stages(items, indexes)
    _validate_dex_part2_major_status_secondary(items, indexes)
    _validate_dex_part2_always_hit_priority(items, indexes)
    _validate_dex_part2_single_stat_stages(items, indexes)
    _validate_dex_part2_minimize_paralysis(items, indexes)
    _validate_dex_part2_evasion_spread_stat_stages(items, indexes)
    _validate_dex_part2_self_heal(items, indexes)
    _validate_single_battle_exclusions(items, indexes, _rows_no_diag(docs.get("move_learnsets")))
    _validate_item_presentations(
        items,
        _rows_no_diag(docs.get("item_presentations")),
        set(indexes["items"]),
    )
    _validate_type_chart(items, _rows_no_diag(docs.get("type_chart")))
    _validate_learnsets(items, _rows_no_diag(docs.get("move_learnsets")), set(indexes["species_forms"]))
    _validate_scenario(items, _rows_no_diag(docs.get("runtime_scenario")), indexes)
    counts = {family: len(value) if isinstance(value, list) else 0 for family, value in docs.items() if family in SOURCE_FILES}
    return ValidationResult(tuple(sorted(set(items))), MappingProxyType(dict(counts)), MappingProxyType(dict(hashes)), pinned_manifest_sha256.upper(), tuple(import_families))


def load_source_documents(source_directory: Path) -> tuple[dict[str, object], dict[str, bytes], tuple[Diagnostic, ...]]:
    documents: dict[str, object] = {}
    raw_documents: dict[str, bytes] = {}
    items: list[Diagnostic] = []
    for family, file_name in SOURCE_FILES.items():
        path = source_directory / file_name
        try:
            raw = path.read_bytes()
        except OSError as error:
            _diag(items, family, "document", "file", "file.read", str(error))
            continue
        raw_documents[family] = raw
        try:
            documents[family] = json.loads(raw.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as error:
            _diag(items, family, "document", "json", "json.decode", str(error))
    return documents, raw_documents, tuple(sorted(items))


def validate_source_bundle(
    source_directory: Path,
    import_families: Sequence[str] = MUTABLE_FAMILIES,
    *,
    pinned_manifest_sha256: str = ACCEPTED_PINNED_MANIFEST_SHA256,
) -> ValidationResult:
    documents, raws, load_diagnostics = load_source_documents(source_directory)
    result = validate_documents(documents, raws, import_families, pinned_manifest_sha256=pinned_manifest_sha256)
    if not load_diagnostics:
        return result
    return ValidationResult(tuple(sorted(set(result.diagnostics + load_diagnostics))), result.counts, result.source_sha256, result.pinned_manifest_sha256, result.import_families)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, default=Path(__file__).resolve().parent / "Initial")
    parser.add_argument("--family", action="append", dest="families")
    parser.add_argument("--pinned-manifest-sha256", default=ACCEPTED_PINNED_MANIFEST_SHA256)
    args = parser.parse_args(argv)
    result = validate_source_bundle(args.source_dir, tuple(args.families) if args.families else MUTABLE_FAMILIES, pinned_manifest_sha256=args.pinned_manifest_sha256)
    print(json.dumps(result.to_dict(), ensure_ascii=False, indent=2, sort_keys=True))
    return 0 if result.is_valid else 1


if __name__ == "__main__":
    raise SystemExit(main())
