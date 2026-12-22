#!/usr/bin/env bash
# Copyright 2026 Prachya Saechua (Caigenix)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Tests publish.sh and results.py against a git repository made for it, with a stand-in for gh.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL: $*" >&2; exit 1; }
expect() { grep -qF -- "$2" "$1" || { cat "$1" >&2; fail "$1 doesn't say: $2"; }; }

git init -q --bare "$work/origin.git"
git clone -q "$work/origin.git" "$work/repo" 2> /dev/null
cd "$work/repo"
git -c user.name=test -c user.email=test@example.com commit -q --allow-empty -m "First"
git push -q origin HEAD:refs/heads/main

mkdir "$work/bin"
printf '#!/bin/sh\necho "$@" >> "%s/gh.log"\n' "$work" > "$work/bin/gh"
chmod +x "$work/bin/gh"
touch "$work/gh.log"
export PATH="$work/bin:$PATH" RUNNER_TEMP="$work" GITHUB_EVENT_PATH="$work/event.json" GITHUB_REPOSITORY=example/project
export NAME="Example suite" RESULTS="$work/bench.json" THRESHOLD=2 BRANCH=gh-pages DIR=benchmarks GH_TOKEN="" RETRY_SECONDS=0

# Run $1 (compare or publish) for commit $2, with a median of $3 ns; its summary is in $work/summary.
run() {
  export COMMIT=$2 GITHUB_STEP_SUMMARY="$work/summary"
  : > "$work/summary"
  cat > "$RESULTS" << JSON
{"benchmarks": [
  {"name": "Encode/8_mean", "run_name": "Encode/8", "run_type": "aggregate", "aggregate_name": "mean", "iterations": 5, "real_time": 999, "cpu_time": 999, "time_unit": "ns", "threads": 1},
  {"name": "Encode/8_median", "run_name": "Encode/8", "run_type": "aggregate", "aggregate_name": "median", "iterations": 5, "real_time": $3, "cpu_time": $3, "time_unit": "ns", "threads": 1}]}
JSON
  cat > "$GITHUB_EVENT_PATH" << JSON
{"repository": {"html_url": "https://github.com/example/project"},
 "head_commit": {"id": "$2", "message": "A change", "timestamp": "2026-01-01T00:00:00Z", "url": "https://github.com/example/project/commit/$2"}}
JSON
  "$here/publish.sh" "$1" > "$work/out" 2>&1 || { cat "$work/out" >&2; fail "$1 $2"; }
}
values() {
  git fetch -q origin gh-pages
  git show FETCH_HEAD:benchmarks/data.js | python3 -I -c '
import json, sys
data = json.loads(sys.stdin.read().split("=", 1)[1])
print(*(f"{e["commit"]["id"][:2]}:{b["name"]}:{b["value"]}" for e in data["entries"]["Example suite"] for b in e["benches"]))'
}

run compare aaaaaaaaaa 100
expect "$work/out" "has no benchmarks/data.js"
run publish aaaaaaaaaa 100
[[ "$(values)" == "aa:Encode/8:100" ]] || fail "the first result: $(values)"
git show FETCH_HEAD:index.html | grep -q 'url=benchmarks/' || fail "the front page"
git show FETCH_HEAD:benchmarks/index.html | cmp -s - "$here/page.html" || fail "the charts' page"

run compare bbbbbbbbbb 150
expect "$work/summary" '| `Encode/8` | 150 ns/iter | 100 ns/iter | `1.50` |'
run compare bbbbbbbbbb 250
expect "$work/out" "::warning title=Benchmark slower::Encode/8"
[[ "$(values)" == "aa:Encode/8:100" ]] || fail "compare changed the branch"

run publish bbbbbbbbbb 150
[[ ! -s "$work/gh.log" ]] || fail "a comment without a slowdown"
run publish cccccccccc 400
expect "$work/gh.log" "repos/example/project/commits/cccccccccc/comments"
expect "$work/benchmark-alert.md" "**Possible slowdown** in Example suite"
run publish cccccccccc 160 # a re-run of the same commit replaces its results
[[ "$(values)" == "aa:Encode/8:100 bb:Encode/8:150 cc:Encode/8:160" ]] || fail "the history: $(values)"

# Another push gets in first: the hook refuses ours once, and the second try goes through.
printf '#!/bin/sh\n[ -f "%s/refused" ] && exit 0\ntouch "%s/refused"\nexit 1\n' "$work" "$work" > "$work/origin.git/hooks/pre-receive"
chmod +x "$work/origin.git/hooks/pre-receive"
run publish dddddddddd 170
[[ -f "$work/refused" && "$(values)" == *"dd:Encode/8:170" ]] || fail "the retry: $(values)"
echo "All passed"
