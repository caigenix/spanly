#!/usr/bin/env python3
# Copyright 2026 Prachya Saechua (Caigenix)
# SPDX-License-Identifier: GPL-3.0-or-later
"""Benchmark results kept as charts on a branch (data.js), from Google Benchmark's JSON.

data.js holds every measured commit, oldest first, as `window.BENCHMARK_DATA = {...}`;
index.html (page.html here) draws it as one chart per benchmark. The format is the one
benchmark-action/github-action-benchmark keeps, so its history carries on. Each value is the
real time per iteration, of the median when the benchmark ran with repetitions, so smaller
is better.

  compare  Results against the latest in data.js: a table in the job summary, and a warning
           for each benchmark over the threshold.
  append   A pushed commit's results are added to data.js, the table goes in the job summary,
           and the comment for the commit is written to --alert when a benchmark is over the
           threshold (publish.sh posts it).

Usage:
  results.py compare --name SUITE --data data.js --results bench.json --commit SHA
                     [--threshold 2.0] [--summary FILE]
  results.py append  --name SUITE --data data.js --results bench.json --event EVENT.json
                     [--threshold 2.0] [--summary FILE] [--alert FILE]
"""
import argparse
import json
import os
import sys
import time

PREFIX = "window.BENCHMARK_DATA = "


def load_data(path):
    """data.js as a dict; a new one when the file doesn't exist yet."""
    if not os.path.exists(path):
        return {"lastUpdate": 0, "repoUrl": "", "entries": {}}
    with open(path, encoding="utf-8") as f:
        text = f.read().strip()
    if not text.startswith(PREFIX):
        sys.exit(f"{path} doesn't start with {PREFIX!r}")
    return json.loads(text[len(PREFIX):].rstrip(";"))


def save_data(path, data):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(PREFIX + json.dumps(data, indent=2) + "\n")


def load_benches(path):
    """Google Benchmark's JSON output as data.js benches: real time per iteration."""
    with open(path, encoding="utf-8") as f:
        benches = json.load(f)["benchmarks"]
    medians = [b for b in benches if b.get("aggregate_name") == "median"]
    benches = medians or [b for b in benches if b.get("run_type") != "aggregate"]
    if not benches:
        sys.exit(f"{path} holds no benchmark results")
    return [{
        "name": b["run_name"] if medians else b["name"],
        "value": b["real_time"],
        "unit": f"{b['time_unit']}/iter",
        "extra": f"iterations: {b['iterations']}\ncpu: {b['cpu_time']} {b['time_unit']}\n"
                 f"threads: {b.get('threads', 1)}",
    } for b in benches]


def fmt(value):
    return f"{value:.4g}" if value < 1000 else f"{value:,.0f}"


def table(current, current_id, previous, threshold):
    """The markdown table, and the names of the benchmarks over the threshold."""
    before = {b["name"]: b for b in previous["benches"]} if previous else {}
    old_id = previous["commit"]["id"][:7] if previous else "none"
    lines = [f"| Benchmark | This: {current_id[:7]} | Previous: {old_id} | Ratio |",
             "|-|-|-|-|"]
    slower = []
    for b in current:
        old = before.get(b["name"])
        if old and old["value"] > 0:
            ratio = b["value"] / old["value"]
            mark = " :warning:" if ratio > threshold else ""
            if mark:
                slower.append(b["name"])
            lines.append(f"| `{b['name']}` | {fmt(b['value'])} {b['unit']} | "
                         f"{fmt(old['value'])} {old['unit']} | `{ratio:.2f}`{mark} |")
        else:
            lines.append(f"| `{b['name']}` | {fmt(b['value'])} {b['unit']} | new | |")
    return "\n".join(lines) + "\n", slower


def write(path, text):
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write(text)


def summary_text(name, body, slower, threshold):
    note = (f"\n{len(slower)} benchmark(s) took over {threshold:g} times as long as the previous "
            "results. CI machines vary: read it as a hint, and run the benchmarks again to check.\n"
            if slower else "")
    return f"## Benchmarks ({name})\n\n{body}{note}\n"


def compare(args):
    data = load_data(args.data)
    entries = data["entries"].get(args.name, [])
    previous = entries[-1] if entries else None
    body, slower = table(load_benches(args.results), args.commit, previous, args.threshold)
    write(args.summary, summary_text(args.name, body, slower, args.threshold))
    for name in slower:
        print(f"::warning title=Benchmark slower::{name} took over {args.threshold:g} times as long "
              "as the latest published results")


def append(args):
    with open(args.event, encoding="utf-8") as f:
        event = json.load(f)
    commit = event.get("head_commit")
    if not commit:
        sys.exit("The event has no head_commit: results are published from a push only")
    data = load_data(args.data)
    data["repoUrl"] = event["repository"]["html_url"]
    entries = data["entries"].setdefault(args.name, [])
    if entries and entries[-1]["commit"]["id"] == commit["id"]:
        entries.pop()  # a re-run of the same commit replaces its results
    previous = entries[-1] if entries else None
    benches = load_benches(args.results)
    now = int(time.time() * 1000)
    entries.append({"commit": commit, "date": now, "tool": "googlecpp", "benches": benches})
    data["lastUpdate"] = now
    save_data(args.data, data)

    body, slower = table(benches, commit["id"], previous, args.threshold)
    write(args.summary, summary_text(args.name, body, slower, args.threshold))
    if slower and args.alert:
        with open(args.alert, "w", encoding="utf-8") as f:
            f.write(f"**Possible slowdown** in {args.name}: {len(slower)} benchmark(s) took over "
                    f"{args.threshold:g} times as long as the previous commit's results.\n\n"
                    f"{body}\nShared CI machines vary a lot, so check before acting on it.\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("compare", "append"):
        p = sub.add_parser(name)
        p.add_argument("--name", required=True, help="the suite: its key in data.js and its heading")
        p.add_argument("--data", required=True, help="the branch's data.js")
        p.add_argument("--results", required=True, help="Google Benchmark's JSON output")
        p.add_argument("--threshold", type=float, default=2.0,
                       help="a ratio over this is flagged (2.0: twice as long)")
        p.add_argument("--summary", default=os.environ.get("GITHUB_STEP_SUMMARY"))
        if name == "compare":
            p.add_argument("--commit", required=True, help="the commit measured")
        else:
            p.add_argument("--event", required=True, help="the push event (GITHUB_EVENT_PATH)")
            p.add_argument("--alert", help="where to write the commit comment, if one is due")
    args = parser.parse_args()
    if args.command == "compare":
        compare(args)
    else:
        append(args)


if __name__ == "__main__":
    main()
