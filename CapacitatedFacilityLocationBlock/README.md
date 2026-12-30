# test/CapacitatedFacilityLocationBlock

A tester which provides initial tests for `CapacitatedFacilityLocationBlock`,
possibly `MCFBlock` and `MCFSolver`, possibly `BinaryKnapsackBlock` and any
specialised `Solver` for it, possibly `LagrangianDualSolver`, `LagBFunction`,
`BendersBFunction`, any `CDASolver` able to handle `C05Function` in the
`Objective` (such as `BundleSolver`), any `Solver` able to handle
(Mixed Integer) Linear Programs (such as `MILPSolver` and its derived classes
`CPXMILPSolver` , `GRBMILPSolver`, etc.), as well as for quite a lot of the 
mechanics of the "core" SMS++ library.

This executable, given the filename and (optionally) filetype of one
Capacitated Facility Location (CFL) instance in one of the several supported
file formats, reads the instance in a `CapacitatedFacilityLocationBlock` and
configures it with the formulation given with `-F`, a
`SimpleConfiguration< std::vector< Configuration * > >` whose only element is
the pair `BlockConfig` + `BlockSolverConfig` of the original `Block`. Some of
the `Solver` of the `BlockSolverConfig` are `R3BSolver`, each of which solves
the `Block` through an R3Block of it, either another
`CapacitatedFacilityLocationBlock` or a `MCFBlock` representing the
continuous relaxation of CFL (as a Min-Cost Flow problem): the extra
`Configuration` of its `ComputeConfig` (the `R3BSCfg-*.txt`) is the vector of
three `Configuration` of the R3Block, the one it is made with [see
`get_R3_Block()`], its `BlockConfig` and the `BlockSolverConfig` of its
`Solver`, and any change of the original `Block` is map\_forward-ed to the
R3Block (but not vice-versa).

According to the value of the `-s` parameter, the Slope Scaling iterations,
this is all: the `Solver` are supposed to be exact (but it may well be that
they are all exactly solving the continuous relaxation), and the lower
bounds of all of them, those that solve the original `Block` and those that
solve an R3Block of it, are compared with each other.

Otherwise, each `R3BSolver` is supposed to be solving some kind of continuous
relaxation and a certain number of rounds of a simple slope scaling heuristic
are ran on its R3Block: the continuous
solution is map\_back-ed to the original `CapacitatedFacilityLocationBlock`,
it is used to temporarily change the facility costs according to the standard
slope scaling idea, and then it is rounded up to obtain a feasible solution
(in this case expecting that the `CapacitatedFacilityLocationBlock` is in the
"splittable" version where continuous X[ i ][ j ] variables are feasible).
This is repeated for a maximum number of iterations, or until the solution
(value) of the relaxation stops changing. In this case the results (both
lower and upper bound) are compared with the optimal value of the other
`Solver`, but not expecting them to be equal. Note that there are at least
four significantly different implementations for the R3Block and its
`Solver`:

* The R3Block is a `CapacitatedFacilityLocationBlock` (in any formulation)
  and the `Solver` is, say, a `:MILPSolver` solving its continuous relaxation
  by standard LP tools, possibly with the dynamic generation of the strong
  forcing constraints to improve the bound.

* The R3Block is a `MCFBlock` solved by a `MCFSolver`: a much weaker bound,
  and the much worse/more fractional solution that comes with it, but
  obtained (possibly, much) faster.

* The R3Block is a `CapacitatedFacilityLocationBlock` in the KF and the
  `Solver` is a `LagrangianDualSolver`, say using `BundleSolver` to drive
  the solution of the Lagrangian Dual and `DPBinaryKnapsackSolver` to solve
  the Lagrangian subproblems: a much stronger bound, and the much better/less
  fractional solution that comes with it, but obtained at a (much) higher
  computational cost.

* The R3Block is a `CapacitatedFacilityLocationBlock` in the "Benders
  friendly" formulation (BenForm), whose hidden `BendersBFunction` separates
  Benders optimality/feasibility cuts from an inner `MCFBlock`; solved as a
  pure LP with an explicit user-cut separation loop (`MILPSolver` with
  `intRelaxIntVars == 2`), it reproduces the natural-formulation LP bound.

This shows how these completely different arrangements can be obtained with
exactly the same executable by just changing the configuration files. Each
arrangement is one list of formulations, all in this directory: `CFLBForm.txt`
(natural-formulation LP vs flow relaxation), `CFLBForm-mcf.txt` (the same with
the LEMON solvers first), `CFLBForm-cuts.txt` (LP + user cuts),
`CFLBForm-ld.txt` and `CFLBForm-ldvscuts.txt` (Lagrangian dual of the knapsack
relaxation) and `CFLBForm-ben.txt` (the Benders formulation), which name the
`CFLBCfg-*.txt` `BlockConfig` and the `CFLBSCfg-*.txt` `BlockSolverConfig`;
these name the `R3BSCfg-*.txt` `ComputeConfig` of the `R3BSolver`, which name
the `R3BCfg-copy.txt` and `R3BCfg-MCF.txt` R3Block `Configuration` and the
`BlockConfig` and `BlockSolverConfig` of the R3Block. All the batch scripts
live in [batches](batches); each one runs from this directory and gives its
list.

All this is possibly repeated a number of times in a loop where data of the
CFLproblem (fixed and transportation costs, demands, capacities, facilities
being open, closed or fixed-open, the problem being splittable or not, and
the maximum number of open facilities) are modified at random. Note that:

* changing the problem type will not go well with the slope scaling heuristic,
  since that only works with the splittable version of the problem;

* the MCF R3Block has an unavoidable issue with negative facility costs,
  that should therefore be avoided if one wants to be sure that the optimal
  values of the continuous relaxation coincide: with the +512 bit of `wchg`
  the random changes never make a facility cost negative;

* the MCF R3Block ignores the maximum number of open facilities, which the
  +1024 bit of `wchg` changes: the bit is set in `batch-cuts`, `batch-ld`
  and `batch-ben`, whose copy R3Block has the row of it as the original
  Block has (bit 3 of `static_constraints` in their `BlockConfig`), with
  the bounds of `batch-ld` compared up to 1e-4, since the bundle stops up
  to some 1e-5 away from the continuous relaxation when the row binds;

* Many `MCFSolver` are based on the algorithms of the rather old
  [MCFClass project](https://github.com/frangio68/Min-Cost-Flow-Class), that
  have a questionable habit of requiring well-scaled absolute numerical
  tolerances to work; this may be necessary, again, when testing the
  `MCFBlock` R3Block, and the same +512 bit sets `dblAbsAcc` of every
  `Solver` of every R3Block to 1e-12 times the largest demand or fixed cost
  and its `dblAAccDSol` to 1e-12 times the largest transportation cost or
  fixed cost per unit of capacity, both at least 1e-12 (and please
  don't complain that this is not `Solver`-independent as it should be: it's
  the `MCFClass` solvers that are not properly implemented).

The usage of the executable is the following:

      ./CFL_test name {-F formulations | -B blockcfg -S solvercfg} [-t typ]
                 [-s niter] [-e seed] [-k wchg] [-n #rounds] [-m #chng]
                 [-q %chng] [-T cmptol] [-v N]
      typ = [C], F, L, ignored if name ends in .nc4
      niter: how many Slope Scaling iterations [0]
      seed: seed of the random generator [1]
      wchg: what to change, coded bit-wise [31]
            0 = facility cost, 1 = transportation cost
            2 = capacities, 3 = demands
            4 = close, 5 = re-open, 6 = fix-open fac.
            7 = change problem type (split/unsplit)
            8 (+256) = change abstract representation
            9 (+512) = set eps & no negative design
            10 (+1024) = maximum number of open facilities
      #rounds: number of changing rounds [40]
      #chng: average number of elements to change [10]
      %chng: probability of any single change [0.5]
      cmptol: relative tolerance of the comparison of the bounds [1e-5]
      N: verbosity, also the intLogVerb of the Solver, which then log on
         the standard output [0]

The [batches](batches) folder collects all the batch scripts; each runs the
test on a set of CFL instances taken from the `data/` folder of the
[CapacitatedFacilityLocationBlock
repo](https://gitlab.com/smspp/capacitatedfacilitylocationblock) (not the very
large ones, so that the tests end in reasonable time):

* [batch](batches/batch) / [batch-s](batches/batch-s): the default arrangement
  (natural-formulation LP vs the MCF flow relaxation), on a largish / small
  set of instances respectively;
* [batch-mcf](batches/batch-mcf): the MCF flow-relaxation arrangement;
* [batch-ben](batches/batch-ben): the Benders-formulation arrangement;
* [batch-cuts](batches/batch-cuts): the LP + user-cuts arrangement;
* [batch-ld](batches/batch-ld) / [batch-ldvscuts](batches/batch-ldvscuts): the
  Lagrangian-dual (knapsack relaxation) arrangement.

The `-s` scripts are restricted to instances small and easy enough that the
test can be run while solving them to integer optimality (required, e.g., to
test changing the problem type from splittable to unsplittable). Whenever the
R3Block is the MCF flow relaxation (the default and `batch-mcf`) the `wchg`
bitmask must include the +512 bit ("set eps & no negative design"), otherwise
the natural-LP and MCF bounds diverge after a few modification rounds. Only
the scenarios that currently pass are registered with `ctest` (see the
`CMakeLists.txt` for the per-batch status).

A makefile is also provided that builds the executable including the
`LagrangianDualSolver` module, the `BundleSolver` module, the `MILPSolver`
module, the `MCFBlock` module, the `BinaryKnapsackBlock` module, together of
course with the core SMS++ library.

A second tester, `CFL_BDS_test`, puts the two Benders decompositions of the
same instance one against the other: the ad hoc one the `Block` carries in
its BenForm formulation, where the `BendersBFunction` separating the cuts is
hidden inside it and its subproblem is an `MCFBlock`, and the generic one of
`BendersDecompositionSolver`, which is given the same problem written as a
master holding the facility-opening `Variable` and one transportation
sub-`Block` per customer. The two describe one problem, hence what is checked
is that they agree with each other and with the monolithic solve, and what is
reported is what each of them costs, in the convex regime and in the MILP one,
with and without the Pareto-optimal cuts. It is built only where
`BendersDecompositionSolver` is in the build, the rest of the suite running
without it, and it reads one of the ORLib instances the `Block` downloads and
unpacks.

All the tests passing give some confidence that no regressions have been
done for the involved `Block` (`CapacitatedFacilityLocationBlock`,
`MCFBlock`, and `BinaryKnapsackBlock`) and the `Solver` used in the
solution process.


## The scenarios of a facility location, and their reduction

`CFLScenarioGenerator` reads a facility location instance and writes a set of
scenarios out of it, the uncertainty being the demand of the customers, plus
the `TwoStageStochasticBlock` that carries them, which is what the reduction
reads:

    ./CFLScenarioGenerator -i <instance.nc4> -o <scenarios.nc4>
                           --tssb-output <tssb.nc4> -n 50 -v 0.5 -s 1
                           --no-validate

`-i` is the instance (required), `-o` where the scenarios go,
`--tssb-output` the file the reduction reads, `-n` how many scenarios, `-v`
how much the demand varies between them, `-s` the seed, and `--no-validate`
skips a slow feasibility check, which also makes what is written depend on
the seed alone. How many scenarios there are is fixed when the file is
written, so a sweep over that number is a file each.

The reduction is asked of `TSSB_scenred_test`, the generic tester of the
scenario reduction of the `TwoStageStochasticBlock` suite, which reads the
same file whatever Block wrote it:

    ./TSSB_scenred_test -i <tssb.nc4> -m cssc -r 5 -c BSCfg-scenred.txt

with `-m` the method (`baseline`, `dupacova`, `bestfit`, `firstfit`, `cssc`),
`-r` how many representatives to keep and `-c` the `BlockSolverConfig`. What
it prints is the value of the whole set, the value of the reduced one and the
relative difference between the two, which is how well the representatives
stand for the whole.

[batches-scenred/batch](batches-scenred/batch) walks the two steps over
instances, numbers of scenarios and of representatives and methods, writing
one file per number of scenarios since the reduction cannot take a smaller
set out of a larger pool, and collects what each run gives into a CSV.


## Authors

- **Antonio Frangioni**  
  Dipartimento di Informatica  
  Università di Pisa


## License

This code is provided free of charge under the [GNU Lesser General Public
License version 3.0](https://opensource.org/licenses/lgpl-3.0.html) -
see the [LICENSE](LICENSE) file for details.

## Lagrangian Branch-and-Bound

The configurations follow `UCBlock/BSPar-BX.txt`, `BXLDCfg.txt` and
`LDRSCfg.txt`. `BSPar-BX.txt` compares `BranchAndXSolver` (using
`LagrangianDualRelaxationSolver` at every node) with `GRBMILPSolver` on the
integer problem. Both have a 120-second budget and one search/MIP thread.
The search is depth-first; branching chooses the most fractional binary
variable and fixes it in its subproblem. All binary groups are eligible.
The exact knapsack solvers are retained from the existing Lagrangian tests.

`LDRSCfg.txt` disables the proximal penalty and performs one unpenalized
solve per node; `ISCfg-LDRS.txt` gives that solve up to 10000 bundle
iterations. `intMaxIter` in these two files has different meanings: primal
recovery iterations in the former, bundle iterations in the latter.
The bundle size and absolute residual stopping criterion follow UCBlock.
These are starting settings for experiments, not tuned performance results.

`BSPar-LDRS.txt` instead compares the root relaxation with the monolithic
MIP. Its first solver solves a relaxation: its other-side bound and its
convexified solution must not be interpreted as an integer incumbent.
Use `get_true_lb()`, `get_true_ub()` and the true-solution methods when
reading integer results directly from `LagrangianDualRelaxationSolver`.

The configuration files and their references are relative to this directory;
run here or provide this directory as the configuration prefix. They require
`BranchAndXSolver`, `LagrangianDualSolver`, `BundleSolver`,
`BinaryKnapsackBlock`, and the Gurobi backend of `MILPSolver` (also used by
the existing `MPBCfg.txt`). Changing only the reference MIP solver does not
change the backend of the bundle master.

`BCfg-BX.txt` explicitly builds the knapsack structure before the solvers
are attached, with continuous assignments (splittable CFL).
`BCfg-BX-unsplittable.txt` also makes assignments binary. In both cases
facility-opening variables are binary. Use these with the generic
`cflblock_solver`, whose CMake target already links `BranchAndXSolver`:

```sh
# From this directory, with a CMake build in ../../build:
../../build/tools/cflblock_solver/smspp_cflblock_solver \
  -c ./ -B BCfg-BX.txt -S BSPar-BX.txt path/to/instance.txt

../../build/tools/cflblock_solver/smspp_cflblock_solver \
  -c ./ -B BCfg-BX-unsplittable.txt -S BSPar-BX.txt path/to/instance.txt
```

Use `-S BSPar-LDRS.txt` to inspect the root relaxation instead; CFL is a
minimization, so the Lagrangian bound is a lower bound. The commands above
use the default ORLib text format; specify `-f F` / `-f L` for the other
supported text formats. `CFL_test` has a separate `-F` formulation-list
interface: these solver configs do not replace that list. For controlled
comparisons of the two integer solvers, use the generic tool as above.
