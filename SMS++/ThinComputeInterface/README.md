# test/ThinComputeInterface

A tester of the parameters of `ThinComputeInterface` on the static type of
the `:Solver` of the modules: `BundleSolver`, `MILPSolver` and
`MILPRelaxationSolver`, `LagrangianDualSolver`, `PrimalProximalHeur` and
`LagrangianDualRelaxationSolver`, `BendersDecompositionSolver`.

A class that redefines some of the `set_par()` or `get_*_par()` of its base
hides all the others when it is the static type of the call, so that
`set_par( "intMaxIter" , 5 )` does not compile and a double given to a class
that only redefines the int version is converted to int. The tester checks
at compile time that each of these classes has all of them, by index and by
name, and then, on an object of each `:Solver`, sets `intMaxIter` by name
and `dblRelAcc` by index and reads back an int parameter set by name and a
double one set by index that the `:Solver` keeps by itself. The classes of the core are checked by `Misc_unit_test` in
`SMS++/test`.

It takes no argument, and it returns 0 if all the checks pass.
