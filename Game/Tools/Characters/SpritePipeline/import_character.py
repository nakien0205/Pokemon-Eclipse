"""Import or verify a built character in the running Unreal Editor.

Usage:
    python import_character.py <out/NAME_sheet.json> [--verify-only]

Needs Unreal Editor open, outside PIE, with its MCP server running. Imports
the sheet texture if it is not in the project yet, then runs
import_character_art.py in the editor with the manifest. `--verify-only`
changes nothing and reports how the project's assets differ from the manifest.

A sheet that is already imported is not re-read from disk by this tool: after
a redraw, reimport the texture in the editor first, then run this.
Exit code 0 means the assets match the manifest and are saved.
"""
import argparse
import json
from pathlib import Path
import sys
import urllib.error

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "Environment/StartTown"))
import editor_rpc

TEXTURE_TOOLS = "editor_toolset.toolsets.texture.TextureTools"
ASSET_TOOLS = "editor_toolset.toolsets.asset.AssetTools"
PROGRAMMATIC = "editor_toolset.toolsets.programmatic.ProgrammaticToolset"
EDITOR_APP = "EditorToolset.EditorAppToolset"


def call(toolset, tool, arguments):
    """Call one editor tool and return its decoded return value."""
    result = editor_rpc.tool("call_tool", {"toolset_name": toolset, "tool_name": tool,
                                           "arguments": arguments})
    text = next(item["text"] for item in result["content"] if item["type"] == "text")
    if result.get("isError"):
        raise RuntimeError(text)
    value = json.loads(text)["returnValue"]
    return json.loads(value) if isinstance(value, str) and value[:1] in "{[" else value


def import_character(manifest_path, verify_only=False):
    """Import or verify one character. Returns the editor script's report."""
    manifest_path = Path(manifest_path).resolve()
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    name, root = manifest["name"], manifest["unreal"]["root"]
    if not root:
        raise SystemExit("The definition has no UNREAL_ROOT; set it and rebuild.")
    if call(EDITOR_APP, "IsPIERunning", {}):
        raise SystemExit("PIE is running. The owner must stop it before importing.")
    texture = f"{root}/Textures/T_{name}_Overworld"
    if not call(ASSET_TOOLS, "exists", {"path": texture}):
        if verify_only:
            raise SystemExit(f"{texture} is not imported; nothing to verify.")
        sheet = manifest_path.with_name(f"{name}_sheet.png")
        call(TEXTURE_TOOLS, "import_file", {"folder_path": f"{root}/Textures",
                                            "asset_name": f"T_{name}_Overworld",
                                            "source_file": sheet.as_posix()})
    manifest["verify_only"] = verify_only
    script = "import json\nDATA = json.loads(" + repr(json.dumps(manifest)) + ")\n" + \
        (HERE / "import_character_art.py").read_text(encoding="utf-8")
    return call(PROGRAMMATIC, "execute_tool_script", {"script": script})


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("manifest")
    parser.add_argument("--verify-only", action="store_true")
    arguments = parser.parse_args()
    try:
        report = import_character(arguments.manifest, arguments.verify_only)
    except urllib.error.URLError:
        raise SystemExit("Cannot reach Unreal MCP at 127.0.0.1:8000. Open the editor and run "
                         "ModelContextProtocol.StartServer 8000 in its console.")
    print(json.dumps(report, indent=2))
    sys.exit(1 if report["mismatches"] or report["dirty"] else 0)


if __name__ == "__main__":
    main()
