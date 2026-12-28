# shellcheck shell=bash
#
# The runs of batch-pump and batch-pump-L, which set ${cases[@]} and
# ${seeds} and source this file: each case with each seed on BSPar-MILP.txt,
# whose rows are the references and the BranchAndXSolver on the
# MILPRelaxationSolver of each back-end with no rounding (r0), the rounding
# (r1) and the feasibility pump (r2, r2f). Each run has to pass the
# cross-check of the tester, and then, on the rows with one thread [see
# sources_found() in batch_common.sh], no true solution may come from the
# rounding or the pump with r0, nor from the pump with r1, and no
# MILPRelaxationSolver may say that it takes intRoundRelaxation 2 as 1. At
# the end, on each back-end that has run, the rounding (r1) and the pump
# (r2, r2f) have to have found a true solution in some run, which the
# knapsacks of type (b) and the planted instances (-P) are there for.

out="$( mktemp )" || exit 1
trap 'rm -f "${out}"; report_skipped' EXIT

declare -A pumped rounded seen

for c in "${cases[@]}"; do
  for e in ${seeds}; do
    print_header "-S ${par} ${c} -e ${e}"
    # the options of the case are split on purpose
    # shellcheck disable=SC2086
    "${exe}" $(verbose_opt) -S "${par}" ${c} -e "${e}" > "${out}" 2>&1
    rv=$?
    if [ -z "${mlf}" ]; then
      cat "${out}"
    else
      cat "${out}" >> "${mlf}"
    fi
    if [ ${rv} -eq 77 ]; then
      SKIPPED_RUNS=$(( SKIPPED_RUNS + 1 ))
      SKIPPED_NAMES+=( "-S ${par} ${c} -e ${e}" )
      continue
    fi
    [ ${rv} -eq 0 ] || exit 1
    if grep -q "intRoundRelaxation 2 taken as 1" "${out}"; then
      echo "a MILPRelaxationSolver runs without the feasibility pump"
      exit 1
    fi
    sources_absent "${out}" '-r0[.]txt$' rounding heuristic || exit 1
    sources_absent "${out}" '^InnerBSCfg-BX-[A-Za-z]+[.]txt$' heuristic ||
      exit 1
    for b in GRB HiGHS CPX SCIP; do
      grep -Eq "sources #[0-9]+ InnerBSCfg-BX-${b}[.-]" "${out}" || continue
      seen[${b}]=1
      n=$( sources_found "${out}" "^InnerBSCfg-BX-${b}-r2f?[.]txt\$" \
                         heuristic )
      r=$( sources_found "${out}" "^InnerBSCfg-BX-${b}[.]txt\$" rounding )
      [[ "${n}${r}" =~ ^[0-9]+$ ]] || exit 1
      pumped[${b}]=$(( ${pumped[${b}]:-0} + n ))
      rounded[${b}]=$(( ${rounded[${b}]:-0} + r ))
    done
  done
done

for b in "${!seen[@]}"; do
  echo "on ${b}MILPSolver the rounding has found ${rounded[${b}]:-0} true" \
       "solutions, the pump ${pumped[${b}]:-0}"
  if [ "${rounded[${b}]:-0}" -eq 0 ] || [ "${pumped[${b}]:-0}" -eq 0 ]; then
    echo "the rounding or the pump on ${b}MILPSolver has found nothing"
    exit 1
  fi
done
