#!/usr/bin/env bash
# Shared implementation of batch-rabax-ld-incr-dfs{,-master}; source only.
# The caller sets DEFAULT_PAR and here to the absolute batches directory.

# Resolve an explicitly supplied executable relative to the launch directory.
if [[ -n "${1:-}" ]]; then
    set -- "$(realpath -m -- "$1")" "${@:2}"
fi
cd "$here/.." || exit 1
source "$here/../../batch_common.sh"
DEFAULT_EXE=./MultiKnapsackAssignBlock_test
parse_batch_args "$@"

if [[ ! -x "$exe" ]]; then
    printf 'Tester not executable: %s\nBuild MultiKnapsackAssignBlock_test first.\n' "$exe" >&2
    exit 1
fi

data="${MKAP_DATA_DIR:-$here/../../../MultiKnapsackAssignBlock/data/txt}"
items="${MKAP_ITEMS:-50 100}"
cases="${MKAP_CASES:-r2-m4 r4-m8}"
correlations="${MKAP_CORRELATIONS:-u w s}"
instances=()
for n in $items; do
    for rm in $cases; do
        for c in $correlations; do
            instance="$data/mkap-n${n}-${rm}-${c}.txt"
            if [[ ! -r "$instance" ]]; then
                printf 'Missing MKAP instance: %s\nFetch the data with the extract_mkab_txt CMake target, or set MKAP_DATA_DIR.\n' "$instance" >&2
                exit 1
            fi
            instances+=("$instance")
        done
    done
done

# Each top-level Solver solves the integer problem, including outer RABaX.
# Do not copy the -R ,r,r flags of the standalone Lagrangian-dual batch.
# The tester cross-checks the bounds and the claimed accuracy automatically.
# Instances and both levels of the search are serial. The outer budget is
# checked between nodes; a node relaxation can exceed that budget.
# Outer MKAP: five hours; Gurobi: five minutes; inner knapsack: five minutes.
for instance in "${instances[@]}"; do
    run_test "$exe" -J -S "$par" "$instance" < /dev/null
done
