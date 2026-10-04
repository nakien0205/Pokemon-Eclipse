"""Submit one prepared editor Python authoring script through observed Slate.

Requires an explicitly supplied textbox ref from the latest Slate snapshot.
This does not launch an editor, enter PIE, or run gameplay.
"""
import argparse
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Environment/StartTown"))
import editor_rpc


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("script")
    parser.add_argument("--ref", required=True)
    arguments = parser.parse_args()
    path = Path(arguments.script).resolve().as_posix()
    answer = editor_rpc.tool("call_tool", {
        "toolset_name": "SlateInspectorToolset.SlateInspectorToolset", "tool_name": "Type",
        "arguments": {"ref": arguments.ref, "text": f'py "{path}"', "submit": True}})
    print(json.dumps(answer))
    if answer.get("isError"):
        raise RuntimeError("Editor script submission failed")


if __name__ == "__main__":
    main()
