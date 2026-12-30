# BundleSolver

The testers of `BundleSolver` whose master problem is solved by
`BDMinQuadSolver`, the master of the bundle, which is not one of the
dependencies of `BundleSolver` and is therefore not in the build of its
`test`; each of them builds a Block whose optimum is known, applies the
BlockSolverConfig of its `BSPar-*.txt`, whose `BundleSolver` are
differential overrides of `BSCfg-bdmq.txt`, and reads the log of the
`BundleSolver`.

- `center_reeval_test`: bit 2 of `intFrcLstSS`, by which the components
  whose value at the stability centre is not known are computed there at
  the beginning of `compute()`, against the same `BundleSolver` without
  the bit (`BSPar-reeval.txt`), after a change of a concave
  `PolyhedralFunction` that keeps its model.
- `center_reeval_shf_test`: the same bit with bit 3 of `intRstAlg`
  (`BSPar-reeval-shf.txt`), on a `LagBFunction` whose inner Block is solved
  by the `HiGHSMILPSolver` of `LBFBSCfg-reeval.txt`, which ends at its first
  iteration after a change known in an interval; it is skipped where the
  build has no HiGHS.
- `cutoff_frc_test`: bit 0 of `intFrcLstSS` after a `kCutOff` at the centre
  that a Modification has changed (`BSPar-cutoff-frc.txt`).
- `cutoff_gap_test`: `dblCutOffGap`, the margin of a cutoff reached by the
  stability centre, with and without it (`BSPar-cutoff-gap.txt`), and its
  index, default and rejected values.

The directory also has the ComputeConfig of `BundleSolver` that the suites
share, each of which writes its own on top of them as a differential
override (`*../BundleSolver/<file> +`, `*../../BundleSolver/<file> +` from
`SMS++/*`): `BSCfg-prox.txt`, the entries that the proximal bundles of the
suites have in common, and `BSCfg-Kelley.txt`, the cutting-plane method of
Kelley, of which the `BSCfg-Kelley.txt` of a suite gives the Solver of the
master. Since a path after `*` is relative to the directory of the tester,
not to the file, these two include no other file; the variants of the
stabilization (`-level`, `-doubly`, `-TR`) are written by each suite on top
of its own ComputeConfig.
