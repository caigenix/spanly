#!/usr/bin/env bash
# Merges the green pull requests of one kind of scheduled task (claude.ai/code/routines), for
# .github/workflows/routine-auto-merge.yml, which sets the rules in the environment:
#   GH_REPO         owner/name
#   KIND            the heading of this kind's table in the job summary
#   TITLE_RE        the titles of this kind's pull requests
#   BRANCH_RE       the branches they come from
#   BLOCK_RE        title or body text that leaves a pull request for the owner
#   ALLOW_RE        every changed file must match it (empty: any file)
#   DENY_RE         no changed file (or its old name) may match it
#   UNCOUNTED_RE    files left out of the line count
#   MAX_LINES       at most this many changed lines
#   REQUIRED_CHECKS check runs that must have passed on the head, one name per line
#   DRY_RUN         non-empty: say what would happen, change nothing
# A pull request that passes every rule and contains today's main is squash-merged; one behind
# main is brought up to date and merged by a later run, once its checks pass again. Titles,
# bodies and file names are data: they reach the shell only through jq and quoted variables.
R="repos/$GH_REPO"
row() {
  echo "#$1: $2"
  echo "| #$1 | $2 |" >> "$GITHUB_STEP_SUMMARY"
}
{
  echo "### ${KIND}${DRY_RUN:+ (dry run)}"
  echo "| PR | Outcome |"
  echo "| --- | --- |"
} >> "$GITHUB_STEP_SUMMARY"

# Oldest first. Titles, bodies and file names are data: they reach
# the shell only through jq and quoted variables.
if ! prs=$(gh api --paginate \
  "$R/pulls?state=open&base=main&sort=created&direction=asc&per_page=100" \
  --jq '.[] | select(.title | test(env.TITLE_RE)) | .number'); then
  echo "::error::could not list the pull requests"; exit 1
fi
[ -z "$prs" ] && row "-" "no open pull request of a scheduled task"

for n in $prs; do
  if ! pr=$(gh api "$R/pulls/$n"); then
    row "$n" "skipped: could not read it"; continue
  fi
  sha=$(jq -r .head.sha <<<"$pr")
  branch=$(jq -r .head.ref <<<"$pr")

  # 1. What the pull request says about itself.
  why=$(jq -r '
    if .draft then "a draft"
    elif .head.repo.full_name != env.GH_REPO then "from a fork"
    elif (.head.ref | test(env.BRANCH_RE) | not) then
      "its branch is not a scheduled task'"'"'s"
    elif any(.labels[]; .name == "hold") then "labelled hold"
    elif ((.title + "\n" + (.body // "")) | test(env.BLOCK_RE)) then
      "it asks for the owner (red on purpose, or review first)"
    else "" end' <<<"$pr")
  if [ -n "$why" ]; then row "$n" "left for the owner: $why"; continue; fi

  # 2. What it changes.
  if ! files=$(gh api --paginate "$R/pulls/$n/files?per_page=100" \
    --jq '.[] | {f: .filename, p: (.previous_filename // ""),
      c: .changes}' | jq -s .); then
    row "$n" "skipped: could not list its files"; continue
  fi
  why=$(jq -r '
    (map(select((.f | test(env.DENY_RE)) or
      (.p != "" and (.p | test(env.DENY_RE)))) | .f) | first) as $deny
    | (map(select(.f | test(env.ALLOW_RE) | not) | .f) | first) as $out
    | (map(select(.f | test(env.UNCOUNTED_RE) | not) | .c) | add // 0)
      as $lines
    | if length == 0 then "it changes no file"
      elif length >= 300 then "it changes 300 files or more"
      elif $deny then "it changes \($deny)"
      elif $out then "it changes \($out)"
      elif $lines > (env.MAX_LINES | tonumber) then
        "\($lines) changed lines (at most \(env.MAX_LINES))"
      else "" end' <<<"$files")
  if [ -n "$why" ]; then row "$n" "left for the owner: $why"; continue; fi

  # 3. Its checks: every one finished and green, and at least one.
  if ! checks=$(gh api --paginate \
    "$R/commits/$sha/check-runs?per_page=100" \
    --jq '.check_runs[] | {n: .name, s: .status,
      c: (.conclusion // "")}' | jq -s .) ||
    ! state=$(gh api "$R/commits/$sha/status" \
      --jq 'if .total_count == 0 then "success" else .state end'); then
    row "$n" "skipped: could not read its checks"; continue
  fi
  why=$(jq -r --arg state "$state" '. as $checks |
    (map(select(.s != "completed")) | length) as $running
    | (map(select(.s == "completed" and
        (.c | IN("success", "skipped", "neutral") | not)) | .n)
        | first) as $red
    | if $red then "red: \($red)"
      elif $state == "failure" or $state == "error" then
        "red: a commit status"
      elif $running > 0 or $state == "pending" then
        "waiting: \($running) check(s) still running"
      elif length == 0 then "waiting: no check has run on its head"
      else
        [env.REQUIRED_CHECKS | split("\n")[] | gsub("^\\s+|\\s+$"; "") | select(length > 0)
          | . as $r | select(any($checks[]; .n == $r and .c == "success")
          | not)] as $missing
        | if ($missing | length) > 0 then
            "waiting: \($missing | join(", ")) not passed yet"
          else "" end
      end' <<<"$checks")
  if [ -n "$why" ]; then row "$n" "$why"; continue; fi

  # 4. Tested on today's main: a pull request behind main is brought
  # up to date, and merged by a later run once its checks pass again.
  if ! behind=$(gh api "$R/compare/main...$sha" --jq .behind_by); then
    row "$n" "skipped: could not compare it with main"; continue
  fi
  if [ "$behind" -gt 0 ]; then
    if [ -n "$DRY_RUN" ]; then
      row "$n" "would be brought up to date with main"
    elif gh api -X PUT "$R/pulls/$n/update-branch" \
      -f expected_head_sha="$sha" > /dev/null; then
      row "$n" "brought up to date with main; merges once green again"
    else
      row "$n" "left for the owner: it conflicts with main"
    fi
    continue
  fi

  # 5. Merge exactly the commit that was checked.
  if [ -n "$DRY_RUN" ]; then row "$n" "would be merged"; continue; fi
  title=$(jq -r .title <<<"$pr")
  if gh api -X PUT "$R/pulls/$n/merge" -f merge_method=squash \
    -f sha="$sha" -f commit_title="$title (#$n)" > /dev/null; then
    gh api -X DELETE "$R/git/refs/heads/$branch" > /dev/null || true
    row "$n" "merged"
  else
    row "$n" "merge failed"
  fi
done
