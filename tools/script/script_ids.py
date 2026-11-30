#!/usr/bin/env python3
"""The field scripts' IDs by their entries' labels, from the script files' ScriptEntry lists.

    script_ids.py header OUTPUT

A zone's script file holds its scripts from ID 1, in the order of its entries, and a global script file those from the
first ID of its range (tools/script/field_commands.json's global_scripts). An entry's label names its ID when the label
is the entry of one ID only: the trainers' shared entry, Trainer_Global_Start, isn't. The labels are unique across the
files, since each starts with its file's subject, so one table names them all.

The header defines SCRIPT_ID(label), for the scripts' commands and map scripts that take a script ID
(RTCallGlobal SCRIPT_ID(ItemGet_Global_Main)); tools/data/event_data.py resolves the labels of the zones' events
with script_ids().
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.data.gen_constants import load  # noqa: E402

SCRIPTS = ROOT / "res/field/scripts"
ENTRY = re.compile(r"^\s+ScriptEntry (\w+)", re.M)


def script_ids() -> dict[str, int]:
    """Each entry label's script ID, for the labels that are the entry of one ID only."""
    return {label: script_id for label, (_, script_id) in script_entries().items()}


def script_entries() -> dict[str, tuple[str, int]]:
    """Each entry label's script file (its name without .s) and script ID, for the labels that are the entry of one ID
    only."""
    files = load("field_scripts")
    firsts = {entry["file"]: entry["first"]
              for entry in json.loads((ROOT / "tools/script/field_commands.json").read_text())["global_scripts"]}
    ids: dict[str, tuple[str, int]] = {}
    repeated: set[str] = set()
    for path in sorted(SCRIPTS.glob("*.s")):
        number = files.get(f"SCRIPTS_{path.stem.upper()}")
        if number is None or path.stem.startswith("init_"):
            continue
        first = firsts.get(number, 1)
        labels = ENTRY.findall(path.read_text())
        for i, label in enumerate(labels):
            if labels.count(label) > 1 or label in ids:
                repeated.add(label)
            ids[label] = (path.stem, first + i)
    return {label: entry for label, entry in ids.items() if label not in repeated}


def header() -> str:
    lines = ["// The field scripts' IDs by their entries' labels, written by tools/script/script_ids.py", "",
             "#ifndef POKEBW2_CONSTANTS_SCRIPT_IDS_H", "#define POKEBW2_CONSTANTS_SCRIPT_IDS_H", "",
             "#define SCRIPT_ID(label) SCRIPT_ID_##label", ""]
    lines += [f"#define SCRIPT_ID_{label} {script_id}" for label, script_id in sorted(script_ids().items())]
    lines += ["", "#endif // POKEBW2_CONSTANTS_SCRIPT_IDS_H", ""]
    return "\n".join(lines)


def main():
    if len(sys.argv) != 3 or sys.argv[1] != "header":
        sys.exit(__doc__)
    output = Path(sys.argv[2])
    text = header()
    if not output.exists() or output.read_text() != text:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(text)


if __name__ == "__main__":
    main()
