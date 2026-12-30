#!/usr/bin/env bash
# tests/batch_common.sh
#
# Shared helpers for SMS++ test batch scripts. Each batch should:
#   1. Source this file: source "$(dirname "$0")/../../batch_common.sh"
#      (adjust the relative path to the batch's depth)
#   2. Set: DEFAULT_EXE, DEFAULT_PAR (and optionally DEFAULT_SLV, DEFAULT_PAR2)
#   3. Call parse_batch_args "$@" to populate $exe / $par / $slv / $mlf
#      from the positional args (with fall-back to defaults)
#   4. Loop over instances, calling run_test "$exe" args... for each. The
#      function appends to $mlf if set, exits on non-zero retVal, and
#      preserves the printed "[<instance> <par> <slv> <ref>]: " prefix.
#
# The argument layout standardised here is:
#   < exe file >  = path of the executable, default: $DEFAULT_EXE
#   < par file >  = BlockSolverConfig file, default: $DEFAULT_PAR
#   < solver >    = 0 or 1, default: $DEFAULT_SLV -- ONLY for the batches that
#                   set DEFAULT_SLV, i.e. that select the Solver from the
#                   command line; where the BlockSolverConfig attaches every
#                   Solver to cross-check, there is nothing to select and the
#                   slot does not exist
#   < log file >  = output log file (no log if absent)
#
# Some batches use two configs (a BlockConfig + a BlockSolverConfig) instead
# of (par, slv); they should set DEFAULT_PAR2 and ignore $slv at run-time.

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# environment
#
# OpenBLAS starts one thread per core as soon as it is loaded, and no tester
# uses them: it runs on one, unless the caller says otherwise

export OPENBLAS_NUM_THREADS="${OPENBLAS_NUM_THREADS:-1}"

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# colors

if [ -t 1 ]; then
    RED='\033[31m'
    GREEN='\033[32m'
    NC='\033[0m'
else
    RED=''
    GREEN=''
    NC=''
fi

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# parse standard batch arguments
#
# Reads the positional args from the caller. Sets globals:
#   exe : argv[1] or $DEFAULT_EXE
#   par : argv[2] or $DEFAULT_PAR
#   slv : argv[3] or $DEFAULT_SLV, only if the batch sets DEFAULT_SLV
#   mlf : the argument past the last one used above, or unset (no log)
#
# The < solver > slot is there only for the batches that declare DEFAULT_SLV;
# for the others the log file is argv[3], so that a batch never carries an
# argument it has no use for.

parse_batch_args() {
    exe="${1:-${DEFAULT_EXE}}"
    par="${2:-${DEFAULT_PAR}}"
    if [ -n "${DEFAULT_SLV+set}" ]; then
        slv="${3:-${DEFAULT_SLV}}"
        mlf="${4:-}"
    else
        slv=""
        mlf="${3:-}"
    fi

    if [ -z "${exe}" ]; then
        echo "batch_common: DEFAULT_EXE not set and no exe argument given" >&2
        exit 1
    fi
}

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# run a single test invocation and check its return value
#
# Usage: print_header <label>
# Prints the "[<label>]:" header on its own line (to $mlf if set, else stdout),
# so the per-round output of the test below it starts on a fresh line. Batches
# whose displayed label differs from the actual executable arguments, or that
# do not exit on error, can reuse this directly.
print_header() {
    if [ -z "${mlf}" ]; then
        printf "[%s]:\n" "$1"
    else
        printf "[%s]:\n" "$1" >> "${mlf}"
    fi
}

# Usage: run_test <exe> <args...>
# Effects:
#   - prints the "[<args>]:" header on its own line (via print_header)
#   - tees stdout/stderr to $mlf if set (else stdout only)
#   - exits 1 if the invocation returns non-zero
#
# The extended per-round log is asked for by the shell variable `verbose`
# (e.g. `verbose=1 ./batch ...` or `verbose=1 ctest ...`), which run_test
# turns into the -v option of the tester, put before its arguments: a number
# asks for that level, `verbose=2 ./batch ...` giving the log of each Solver,
# and 0 or nothing for none. A program that is not a tester, and so does not
# understand -v, is run by run_cmd, which does all the rest the same.

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# the Frank-Wolfe decomposition of the same instance
#
#   fw_run < instance file > [ further arguments ]
#
# A battery that walks the instances of a Block can hand each of them to the
# generic Frank-Wolfe tester as well, which it receives as its second
# executable ($fwexe): the instance is read K times into a father Block whose
# Objective couples the copies, and the value FrankWolfeSolver computes by
# decomposing it is cross-checked against the monolithic :MILPSolver of the
# same configuration. The configurations are those of the suite, like every
# other Solver's: the meta-BlockSolverConfig of the father is $fwpar, named
# FatherBSPar*.txt since the father is what this tester adds to the Block of
# the suite, and $fwargs is whatever else the Block asks for (the BlockConfig
# of the formulation, the variable groups, the father objective). Nothing is
# run if the battery was given no such executable, i.e., if FrankWolfeSolver
# is not in the build.

fw_run() {
    [ -n "${fwexe:-}" ] && [ -x "${fwexe}" ] || return 0
    run_test "${fwexe}" -S "${fwpar:-FatherBSPar.txt}" ${fwargs:-} "$@"
}

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# the runs of every combination of some parameters
#
#   sweep < name > "< values >" [ < name > "< values >" ... ] -- < command >
#
# Runs the command once for each combination of the values, the variable of
# each name set to its value, the first name varying the slowest: a battery
# that sweeps the parameters of a generated instance writes the list of the
# values of each and the command that uses them, rather than the nest of
# loops.

sweep() {
    if [ "$1" = "--" ]; then
        shift
        "$@"
        return
    fi
    local __sweep_name=$1 __sweep_values=$2 __sweep_value
    shift 2
    for __sweep_value in ${__sweep_values}; do
        printf -v "${__sweep_name}" '%s' "${__sweep_value}"
        sweep "$@"
    done
}

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

# A run that exits with 77 had nothing to do rather than failing: the tester
# answers that when the configuration it is given names only Solver that this
# build does not have, which is what an external library that is not there
# looks like from here [see drop_missing_Solvers() of common_utils.cpp]. Those
# runs are counted and named at the end of the battery, and they do not stop
# it, while any other nonzero status does.

SKIPPED_RUNS=0
SKIPPED_NAMES=()

# Usage: report_skipped
# Says how many runs were skipped and which, if any; it is the EXIT trap of
# every battery, and a battery that sets an EXIT trap of its own calls it
# there
report_skipped() {
    [ "${SKIPPED_RUNS}" -gt 0 ] || return 0
    echo "${SKIPPED_RUNS} run(s) skipped, the build not having their Solver:"
    printf "  [%s]\n" "${SKIPPED_NAMES[@]}"
}
trap report_skipped EXIT

# Usage: abs_path <path>
# prints the path made absolute, relative to the current directory
abs_path() {
    printf '%s/%s\n' "$( cd "$( dirname "$1" )" && pwd )" "$( basename "$1" )"
}

# Usage: enter_work_dir <file>...
# moves the battery into a temporary directory of its own, removed at the
# end, so that what its tools write in the directory where they run (e.g.,
# a file named by a configuration) lands neither in the suite nor in the
# same file as another battery that ctest -j runs at once; if the battery
# fails, the given files of the directory are printed first. The directory
# where the battery was started is ${start}, and $mlf is made absolute:
# every other name that the battery gives after this is to be made
# absolute too, those of the configurations by the -c option of the tester
enter_work_dir() {
    start="${PWD}"
    [ -n "${mlf}" ] && mlf="$( abs_path "${mlf}" )"
    work="$( mktemp -d )" || exit 1
    WORK_SHOW=( "$@" )
    trap 'show_work_files $?; rm -rf "${work}"; report_skipped' EXIT
    cd "${work}" || exit 1
}

# Usage: show_work_files <exit status>
# prints the files of enter_work_dir that are there, if the status is not 0
show_work_files() {
    [ "$1" -ne 0 ] || return 0
    local _f
    for _f in "${WORK_SHOW[@]}"; do
        [ -f "${work}/${_f}" ] || continue
        echo "${_f}:"
        cat "${work}/${_f}"
    done
}

# Usage: run_logged <header> <exe> <args...>
# the run of run_test and run_cmd, under the header given
run_logged() {
    local _hdr=$1 _exe=$2
    shift 2
    print_header "${_hdr}"
    if [ -z "${mlf}" ]; then
        "${_exe}" "$@"
    else
        "${_exe}" "$@" >> "${mlf}"
    fi
    local _rv=$?
    if [ ${_rv} -eq 77 ]; then
        SKIPPED_RUNS=$(( SKIPPED_RUNS + 1 ))
        SKIPPED_NAMES+=( "${_hdr}" )
        return 0
    fi
    if [ ${_rv} -ne 0 ]; then
        exit 1
    fi
}

# Usage: verbose_opt
# prints the -v option that the shell variable `verbose` asks for, or nothing:
# run_test puts it before the arguments of the tester, and a battery that runs
# a tester by itself (its output piped or parsed) writes $(verbose_opt) there
verbose_opt() {
    case "${verbose:-0}" in
        0) ;;
        *[!0-9]*) printf '%s\n' -v ;;
        *) printf '%s\n' "-v${verbose}" ;;
    esac
}

# Usage: need_files <file or glob>...
# exits 1, naming it, if one of the files is missing or a glob matches
# nothing: a battery whose instances are not there fails rather than
# passing with no run
need_files() {
    local _f
    for _f in "$@"; do
        if ! compgen -G "${_f}" > /dev/null; then
            echo "$(basename "$0"): ${_f} is missing" >&2
            exit 1
        fi
    done
}

# - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# the sources of the true solutions of the BranchAndXSolver
#
# A tester that prints the lines of print_incumbent_sources() of
# common_utils.h,
#
#   sources #k <inner> threads t nodes v found r u h taken r u h
#
# has them read by these two on its output file; the sources are named
# relaxation, rounding and heuristic, and only the lines with one thread are
# read, the counts of a parallel exploration depending on the order in which
# its workers meet the solutions.

# Usage: sources_found <output file> <regex> <source>
# prints the true solutions of the source found by the BranchAndXSolver whose
# <inner> matches the extended regex, summed over their lines
sources_found() {
    awk -v re="$2" -v src="$3" '
        BEGIN { c = 11; if ( src == "relaxation" ) c = 9
                if ( src == "rounding" ) c = 10 }
        $1 == "sources" && $4 == "threads" && $5 == 1 && $3 ~ re { n += $c }
        END { print n + 0 }' "$1"
}

# Usage: sources_absent <output file> <regex> <source>...
# returns 1, naming the line, if a BranchAndXSolver whose <inner> matches the
# extended regex has found a true solution of one of the sources
sources_absent() {
    local _out=$1 _re=$2 _src
    shift 2
    for _src in "$@"; do
        local _line
        _line=$( awk -v re="${_re}" -v src="${_src}" '
            BEGIN { c = 11; if ( src == "relaxation" ) c = 9
                    if ( src == "rounding" ) c = 10 }
            $1 == "sources" && $4 == "threads" && $5 == 1 && $3 ~ re &&
            $c > 0 { print; exit }' "${_out}" )
        if [ -n "${_line}" ]; then
            echo "a ${_src} source where there may be none:${_line}"
            return 1
        fi
    done
}

run_test() {
    local _exe=$1
    shift
    run_logged "$*" "${_exe}" $(verbose_opt) "$@"
}

run_cmd() {
    local _exe=$1
    shift
    run_logged "$*" "${_exe}" "$@"
}

