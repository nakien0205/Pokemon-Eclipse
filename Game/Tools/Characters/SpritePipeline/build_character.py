"""Check a hand-pixel character definition and, if it passes, export it.

Usage:
    python build_character.py <definition.py> [--out <dir>] [--check-only]

Exit code 0 means no ERROR findings. Export never runs while an ERROR stands,
so a sprite sheet on disk always came from a definition that passed.
"""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sprite_checks import ERROR, check_character
from sprite_model import load_character
import sprite_render


def build(definition, out=None, check_only=False):
    """Check then export one definition file. Returns the process exit code."""
    definition = Path(definition).resolve()
    character = load_character(definition)
    findings = check_character(character)
    for finding in findings:
        print(finding)
    errors = sum(1 for finding in findings if finding.severity == ERROR)
    print(f"{character.name}: {errors} errors, {len(findings) - errors} warnings")
    if errors:
        print("Not exported. Fix every ERROR and run again.")
        return 1
    if not check_only:
        result = sprite_render.export(character, Path(out) if out else definition.parent / "out")
        print(f"Exported {result['frames']} frames and {result['clips']} clip previews.")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("definition")
    parser.add_argument("--out")
    parser.add_argument("--check-only", action="store_true")
    arguments = parser.parse_args()
    sys.exit(build(arguments.definition, arguments.out, arguments.check_only))


if __name__ == "__main__":
    main()
