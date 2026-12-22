#!/usr/bin/env bash
# Copyright 2026 Prachya Saechua (Caigenix)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# benchmark's steps (action.yml), run in the checked-out repository:
#   publish.sh compare   Compare RESULTS with the latest on BRANCH, in the job summary.
#   publish.sh publish   Add RESULTS to DIR/data.js on BRANCH, with the page that draws it.
# From action.yml: NAME, RESULTS, THRESHOLD, BRANCH, DIR, COMMIT and GH_TOKEN.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)

git_bot() {
  git -c user.name="github-actions[bot]" \
    -c user.email="41898282+github-actions[bot]@users.noreply.github.com" "$@"
}

case "${1:-}" in
  compare)
    data="$RUNNER_TEMP/benchmark-data.js"
    if ! git ls-remote --exit-code --heads origin "$BRANCH" > /dev/null ||
      ! git fetch -q --depth=1 origin "$BRANCH" || ! git show "FETCH_HEAD:$DIR/data.js" > "$data" 2> /dev/null; then
      echo "$BRANCH has no $DIR/data.js to compare with yet"
      exit 0
    fi
    python3 -I "$here/results.py" compare --name "$NAME" --data "$data" --results "$RESULTS" \
      --commit "$COMMIT" --threshold "$THRESHOLD"
    ;;
  publish)
    if ! git ls-remote --exit-code --heads origin "$BRANCH" > /dev/null; then
      # The first run: a branch with one page that leads to the charts.
      blob=$(printf '<!doctype html>\n<meta http-equiv="refresh" content="0; url=%s/">\n<a href="%s/">Benchmarks</a>\n' "$DIR" "$DIR" |
        git hash-object -w --stdin)
      tree=$(printf '100644 blob %s\tindex.html\n' "$blob" | git mktree)
      commit=$(git_bot commit-tree "$tree" -m "GitHub Pages: benchmark results ($DIR/)")
      git push -q origin "$commit:refs/heads/$BRANCH"
    fi
    # Another job may push to the branch between our fetch and our push: then start again from
    # its commit.
    pages="$RUNNER_TEMP/benchmark-pages" alert="$RUNNER_TEMP/benchmark-alert.md" summary="$RUNNER_TEMP/benchmark-summary.md"
    for try in 1 2 3 4 5; do
      rm -rf "$pages" "$alert" "$summary"
      git fetch -q --depth=1 origin "$BRANCH"
      git worktree prune
      git worktree add -q --detach "$pages" FETCH_HEAD
      python3 -I "$here/results.py" append --name "$NAME" --data "$pages/$DIR/data.js" --results "$RESULTS" \
        --event "$GITHUB_EVENT_PATH" --threshold "$THRESHOLD" --alert "$alert" --summary "$summary"
      cp "$here/page.html" "$pages/$DIR/index.html"
      git -C "$pages" add "$DIR/data.js" "$DIR/index.html"
      (cd "$pages" && git_bot commit -q -m "GitHub Pages: benchmark results for ${COMMIT::7} ($DIR/)")
      if git -C "$pages" push -q origin "HEAD:refs/heads/$BRANCH"; then
        git worktree remove --force "$pages"
        cat "$summary" >> "$GITHUB_STEP_SUMMARY"
        if [[ -f "$alert" ]]; then
          gh api "repos/$GITHUB_REPOSITORY/commits/$COMMIT/comments" -F "body=@$alert" > /dev/null
        fi
        exit 0
      fi
      sleep $((try * ${RETRY_SECONDS:-5}))
    done
    echo "::error::Couldn't push the benchmark results to $BRANCH"
    exit 1
    ;;
  *) echo "usage: publish.sh compare|publish" >&2; exit 2 ;;
esac
