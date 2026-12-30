# test/LukFiBlock

A small main for running tests with
[LukFiBlock](https://gitlab.com/smspp/lukfiblock): `LukFi_test
[LukFi_file [BlockSolverConfig_file [f*]]]` loads one from `LukFi_file`
(`LukFiB.txt`, the convex function Maxquad, by default), attaches the
`BundleSolver` of `BlockSolverConfig_file` (`BSCfg.txt`, whose master problem
is solved by Gurobi, see `MPBCfg.txt`) and solves it; given the optimal value
`f*`, it fails unless the value found is `f*` up to `1e-6` relative. The
battery `batches/batch`, which `ctest` runs, does so on the 18 convex
functions of `instances/` whose optimal value is known; the nonconvex ones
are refused by the `BundleSolver`.

A makefile is also provided that builds the executable including the
`BundleSolver` module and all its dependencies, in particular
`MILPSolver` (and, obviously, the core SMS++ library).


## Authors

- **Antonio Frangioni**  
  Dipartimento di Informatica  
  Università di Pisa

- **Enrico Gorgone**  
  Dipartimento di Matematica ed Informatica  
  Università di Cagliari

- **Donato Meoli**  
  Dipartimento di Informatica  
  Università di Pisa


## License

This code is provided free of charge under the [GNU Lesser General Public
License version 3.0](https://opensource.org/licenses/lgpl-3.0.html) -
see the [LICENSE](LICENSE) file for details.
