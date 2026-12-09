#!/bin/sh
# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0

# Reset a local run so it can be started again.
# Deletes branches example_autosearch_run and example_autosearch_run_*,
# examples/autosearch-p4/work, and uncommitted agent files in
# examples/autosearch-p4. task_additions.md is kept. The rest of the
# repository is not cleaned.
#
#   sh autosearch/clean.sh
#   sh autosearch/clean.sh feature/autosearch_example

set -eu

BASE_BRANCH="${1:-feature/autosearch_example}"
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
REPO=$(git -C "$SCRIPT_DIR" rev-parse --show-toplevel)

cd "$REPO"

if ! git show-ref --verify --quiet "refs/heads/$BASE_BRANCH"; then
    echo "Local branch $BASE_BRANCH does not exist" >&2
    exit 1
fi

echo "Removing uncommitted run files in examples/autosearch-p4"
git restore --staged --worktree -- examples/autosearch-p4
git ls-files --others --exclude-standard -- examples/autosearch-p4 |
while IFS= read -r path; do
    case "$path" in
        examples/autosearch-p4/task_additions.md) ;;
        *) rm -f "$path" ;;
    esac
done
rm -rf examples/autosearch-p4/tmp examples/autosearch-p4/work

current=$(git branch --show-current)
if [ "$current" != "$BASE_BRANCH" ]; then
    git switch "$BASE_BRANCH"
fi

git for-each-ref --format='%(refname:short)' refs/heads |
while IFS= read -r branch; do
    case "$branch" in
        example_autosearch_run|example_autosearch_run_*)
            if [ "$branch" = "$BASE_BRANCH" ]; then
                continue
            fi
            echo "Deleting local branch $branch"
            git branch -D "$branch"
            ;;
    esac
done

echo "Run reset. Current branch: $(git branch --show-current)"
