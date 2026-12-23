#!/usr/bin/env python3
"""Turn Cooja logs into results.

Usage: python analysis/analyze_results.py logs/*.log
Writes results/summary.json and results/summary.md.
"""
import json
import re
import sys
from collections import defaultdict
from pathlib import Path
from statistics import mean

# Leave out the first 5 minutes, while the network forms, and the last seconds,
# so that every counted report had time to arrive.
START, END = 300, 1490

# Tmote Sky currents in mA at 3 V, from the datasheet.
VOLTS = 3.0
CURRENT = {"cpu": 1.8, "lpm": 0.0545, "tx": 17.4, "listen": 18.8}

FILENAME = re.compile(r"(\d+)nodes_(adaptive|periodic)_seed(\d+)")
LINE = re.compile(r"^(\d+) (\d+) (TX|RX|ENERGY) (.*)$")


def analyze(lines):
    """Measure one run."""
    sent, received, hops = set(), set(), []
    energy = defaultdict(list)
    for line in lines:
        match = LINE.match(line.strip())
        if not match:
            continue
        seconds, node, kind = int(match[1]) / 1e6, int(match[2]), match[3]
        values = match[4].split()
        if kind == "TX" and START <= seconds < END:
            sent.add((node, int(values[0])))
        elif kind == "RX":
            report = (int(values[0]), int(values[1]))
            if report not in received and START <= seconds < END:
                hops.append(int(values[3]))
            received.add(report)
        elif kind == "ENERGY" and START <= seconds and node != 1:
            energy[node].append([int(v) for v in values])
    if not sent or not energy:
        raise ValueError("no reports or energy lines found")

    joules = defaultdict(list)
    samples = 0
    for readings in energy.values():
        cpu, lpm, deep, tx, listen, _, taken = (b - a for a, b in zip(readings[0], readings[-1]))
        ticks = readings[0][5]
        samples += taken
        minutes = (len(readings) - 1)
        for name, value in (("cpu", cpu), ("lpm", lpm + deep), ("tx", tx), ("listen", listen)):
            # mJ per minute, for one node
            joules[name].append(VOLTS * CURRENT[name] * value / ticks / minutes)
    parts = {name: mean(values) for name, values in joules.items()}
    return {
        "nodes_reporting": len({node for node, _ in sent}),
        "reports_sent": len(sent),
        "delivered_percent": 100 * len(sent & received) / len(sent),
        "mean_hops": mean(hops) if hops else None,
        "radio_send_mj_per_min": parts["tx"],
        "radio_listen_mj_per_min": parts["listen"],
        "total_mj_per_min": sum(parts.values()),
    }


def main(paths):
    runs = defaultdict(list)
    for path in map(Path, paths):
        nodes, mode, _ = FILENAME.search(path.name).groups()
        try:
            runs[int(nodes), mode].append(analyze(path.read_text().splitlines()))
        except ValueError as error:
            raise SystemExit(f"{path}: {error}")

    summary = [
        {
            "nodes": nodes,
            "mode": mode,
            "runs": len(results),
            **{
                key: {"mean": mean(r[key] for r in results), "min": min(r[key] for r in results),
                      "max": max(r[key] for r in results)}
                for key in results[0]
            },
        }
        for (nodes, mode), results in sorted(runs.items())
    ]

    rows = [
        ("Reports sent", "reports_sent", 0),
        ("Reports delivered (%)", "delivered_percent", 1),
        ("Mean hops to the sink", "mean_hops", 2),
        ("Radio sending, per node (mJ/min)", "radio_send_mj_per_min", 2),
        ("Radio listening, per node (mJ/min)", "radio_listen_mj_per_min", 1),
        ("Total energy, per node (mJ/min)", "total_mj_per_min", 1),
    ]
    text = []
    for nodes in sorted({s["nodes"] for s in summary}):
        by_mode = {s["mode"]: s for s in summary if s["nodes"] == nodes}
        if len(by_mode) < 2:
            continue
        periodic, adaptive = by_mode["periodic"], by_mode["adaptive"]
        text += [f"### {nodes} nodes", "", "| Measure | Periodic | Adaptive | Change |", "| --- | --- | --- | --- |"]
        for label, key, digits in rows:
            a, b = periodic[key], adaptive[key]
            cells = [f"{x['mean']:.{digits}f} ({x['min']:.{digits}f} to {x['max']:.{digits}f})" for x in (a, b)]
            change = b["mean"] - a["mean"] if key == "delivered_percent" else 100 * (b["mean"] / a["mean"] - 1)
            unit = " points" if key == "delivered_percent" else "%"
            text.append(f"| {label} | {cells[0]} | {cells[1]} | {change:+.1f}{unit} |")
        text += ["", f"Mean of {periodic['runs']} periodic and {adaptive['runs']} adaptive runs, with the lowest and highest in brackets.", ""]

    out = Path(__file__).resolve().parent.parent / "results"
    out.mkdir(exist_ok=True)
    (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    (out / "summary.md").write_text("\n".join(text))
    print("\n".join(text))


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
