"""Generate the Wokwi browser projects from the two-board wiring diagram."""
import json
from pathlib import Path


def split_diagram(source: Path, board: str) -> dict:
    diagram = json.loads(source.read_text(encoding="utf8"))
    parts = {part["id"]: part for part in diagram["parts"]}
    # Follow the nets from one MCU. Fail if someone adds a wire between boards.
    neighbors = {name: set() for name in parts}
    # Each standalone project gets its own Serial Monitor below.
    wires = [wire for wire in diagram["connections"]
             if not any(pin.startswith("$serialMonitor:") for pin in wire[:2])]
    for start, end, *_ in wires:
        a, b = start.split(":")[0], end.split(":")[0]
        neighbors[a].add(b)
        neighbors[b].add(a)
    pending, selected = [board], set()
    while pending:
        part = pending.pop()
        if part not in selected:
            selected.add(part)
            pending.extend(neighbors[part] - selected)
    if {"tx", "rx"} <= selected:
        raise ValueError("The TX and RX circuits must be independent")

    # Text has no pins. Keep the labels belonging to the exported board.
    selected.update(name for name, part in parts.items()
                    if part["type"] == "wokwi-text" and name.startswith(board + "_"))
    origin = parts[board]
    diagram["parts"] = [
        dict(part, left=part["left"] - origin["left"], top=part["top"] - origin["top"])
        for name, part in parts.items() if name in selected
    ]
    diagram["connections"] = [
        [f"{board}:TX", "$serialMonitor:RX", "", []],
        [f"{board}:RX", "$serialMonitor:TX", "", []],
        *(wire for wire in wires if wire[0].split(":")[0] in selected),
    ]
    diagram["serialMonitor"] = {"display": "always", "newline": "lf"}
    return diagram
