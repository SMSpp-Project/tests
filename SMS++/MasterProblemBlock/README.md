# test/MasterProblemBlock

A tester of the `Solver` of a `MasterProblemBlock` on synthetic master
problems of a bundle method, which compares the `Solver` of `MPBSolvers.txt`
with the first one, the `GRBMILPSolver` of the masters of
[PolyhedralFunctionBlock](../PolyhedralFunctionBlock), in the status, in the
value of the master problem and in the step, while the master problem is
changed as a bundle method changes it (cuts added and removed, serious
steps, t, the box, the lower bounds, the level and the linear part); what is
generated and what is compared is described at the head of `test.cpp`.

The other `Solver` are the `:MILPSolver` that solve a convex QP, each by an
`MPBCfg-<backend>.txt` of this directory (an override of `QPCfg.txt`, whose
comment says what it changes and why), and the `BDMinQuadSolver` of
`MPBCfg-BDMQ-level.txt` of PolyhedralFunctionBlock; those that the build
has not are left out, and a `Solver` that does not handle a master problem
is reported as "n.a.". The image of the CI has all of them but
`CPXMILPSolver`, `PERMONMILPSolver` and `PDHCGMILPSolver`, and the
batteries of GitHub build without `MOSEKMILPSolver`. `HiGHSMILPSolver` is
compared by HiPO, its interior point, and `ClarabelMILPSolver` also on 8
threads. `SCIPMILPSolver`, `PIPSMILPSolver`, `QuadProgMILPSolver`,
`QPMADMILPSolver`, `FASTQPAMILPSolver`, `PERMONMILPSolver` and
`PDHCGMILPSolver` are not compared, since they fail on master problems that
the others solve (the spatial branching of SCIP ending with an error of its
LP, the factorization of PIPS-IPM++ failing, a finite step given by the
regularized Hessian of quadprog and qpmad on an unbounded dual master, the
degenerate dual of a dual master with hundreds of cuts, whose bounds are
rows, that FASTQPA, meant for few rows, does not solve, while it solves the
primal masters, a breakdown of SMALXE of PermonQP on primal masters of the
level stabilization, whose Hessian is singular, and the first-order method
of PDHCG, which does not tell a master with no solution and stops at its
time limit): the comment of `MPBSolvers.txt` gives the details.

The usage of the executable is the following:

       ./MasterProblemBlock_test -S MPBSolvers.txt [options]
       -N, --nvar <n>      variables [10]
       -K, --ncmp <n>      hard components [1]
       -M, --ncut <n>      initial cuts of each component [5]
       -V, --pvert <p>     probability that a cut is vertical [0]
       -L, --lb <0|1|2>    a lower bound on each component, 2 as a flat
                           cut g = 0 [0]
       -s, --stab <n>      0 proximal, 1 level, 2 doubly stabilized, 3
                           none, 4 trust region, as intMPStbl of
                           BundleSolver; 3 wants the master problem to be
                           bounded by -x 2, or -g 1, or -L 1 with -b 0 [0]
       -l, --level <0|1>   the same as -s 0 and -s 2
       -x, --box <n>       box on no (0), half (1), all (2) the
                           variables, or 10 D + S on few (D = 1), many
                           (2), all (3) of them on the lower (S = 1),
                           upper (2) or both (3) sides [0]
       -b, --linear <0|1>  a linear part [0]
       -d, --dual <0|1>    the dual master problem [0]
       -g, --global <0|1>  a global lower bound [0]
       -r, --xref <tol>    the first dual master also with the lazy
                           reference of tolerance tol [0]
       -a, --aref <r>      the first master also with the constants
                           recomputed exactly every r moves [0]
       -i, --impr <eps>    the improvement cutoff eps to all the Solver
                           but the first, in the raw form [none]
       -u, --upcut <eps>   dblUpCutOff C - eps to all the Solver but the
                           first, in the raw form [none]
       -t, --tmin <t>      t log-uniform in [ tmin , tmax ] [ t uniform
                           in [ 0.1 , 10.1 ] ]
       -T, --tmax <t>      [ tmin ]
       -I, --infeas <p>    probability that a new level is below a lower
                           bound of the model, i.e., an empty level set [0]
       -p, --pform <0|1>   the first master also in the other form, and
                           the identities of the step scale t~ of
                           MasterProblemBlock::get_step_scale(): d* =
                           - t~ z*, - v* = Sigma* + 2 D*_{t~}( z* ) and
                           0 <= Delta* <= - v*, and the same v*, Sigma*,
                           || z* ||^2, mass and t~ in the two forms [0]
       -A, --nadd <n>      cuts added in a round [-m]
       -R, --nrem <n>      cuts removed in a round [-m]
       -B, --bsize <n>     slots of each component [3 M + 10]
       -W, --wzero <w>     a removal takes, with probability -O, a cut
                           whose multiplier in the master of the first
                           Solver has been zero in its last w solves [0,
                           none]
       -O, --pold <p>      the probability of -W [1]
       -X, --drop <r>      after r rounds, a Solver but the first whose
                           mean time of the re-solves is more than -F
                           times the least one is dropped [0, never]
       -F, --dropf <F>     the factor of -X [10]
       -C, --compare <n>   1 compare with the first Solver, 0 certify
                           each Solver by itself on the sequence of the
                           tester alone, 2 both [1]
       -G, --certbar <e>   the bar of the certificate [1e-6]
       -Y, --nyvar <n>     variables added (-k 256) or removed (-k 512)
                           in a round [1]
       -z, --vscale <s>    scale of the values [1]
       -Z, --bscale <s>    scale of the box [1]
       -P, --pmean <0|1>   the periods c of -w are mean ones, each change
                           with probability 1 / c in a round [0]
       -y, --plant <p>     probability, in a round, of a pair of vertical
                           rows that empties the master, with -C 0 or 2
                           [0]
       -o, --only <i[-j]>  only the entries i (to j) of the list of -S,
                           counted from 1, comma-separated [all]
       -f, --fcut <m>      the vertical rows are the feasibility cuts of
                           a region of m facets [0, none]

besides the options -e (the seed, 0 by default), -k, -n, -m, -q and -w
of the rounds of changes,
the last giving pairs b:c by which the changes of the bits b of -k happen
every c rounds instead of with probability q (e.g., `-w 4:5,72:3`, the
serious step every 5 rounds, t and the level every 3). With -A larger than
-R, -W and -w the rounds are the long sequences of master problems of a
bundle method, and -X leaves out early a Solver that does not re-optimize.

With `-C 0` no `Solver` is the reference: the sequence of master problems
is that of the tester alone, the same for every `Solver`, stabilization and
form (the centre moves along a trial step of the tester, the level is put
so that a point of the level set is known, the old cuts of `-W` are those
not active at the trial point), and each master is certified by the dual
value of the multipliers that the `Solver` writes in it, its gap and dual
feasibility within `-G`. A master is empty by construction when `-I` has
put its level below a lower bound of the model or when a pair of vertical
rows of `-y` is in it (two rows whose sum is 0 <= - e, e > 0); since the
removals of a bundle method would seldom break such a pair, the master
would then stay empty, hence in each round after every vertical row is
removed with probability 1/2 until the pair is broken. Every `Solver` must
give the status of an empty master (`kInfeasible` in the primal form,
`kUnbounded` in the dual one), or stop with no verdict, which is counted;
a solution of it, or an exception, is a failure. With `-f m` the vertical
rows are those of a bundle method on a function with a constraint part
(e.g., the feasibility cuts of a Benders decomposition): each component
has a feasible region of m facets that contains x_bar, a vertical cut of
a round with no serious step is the facet most violated at the trial
point of the masters just solved (a diagonal cut if that point is
feasible), which it cuts off while holding at x_bar, added by
`MasterProblemBlock::add_cut()` as a vertical row as `BundleSolver` adds
it, a serious step stays in the region, and with the trust region or no
stabilization the vertical rows are not removed, as `BundleSolver` keeps
the vertical items out of base there (`intVrtMng`); being active where the
masters go, they make them harder, while the random ones of `-V` alone
seldom are. If the trial step of the
tester does not decrease the model (e.g., it is zero), the level is above
the model at the centre, so that d = 0 is the solution. At the end, a line
`<Solver> cert:` gives the certified solves, the failures, the worst gap
and feasibility, the solves per decade of accuracy and the empty masters
told and untold, a line `sequence:` the masters, the empty ones and those
with a zero trial step, and a line `<Solver> time:` the time of the
solves split, as a first approximation, into that of the routine of the
library of the back-end that solves (the `ePhaseSolve` of
`MILPSolver::get_phase_time()`, all of it for `BDMinQuadSolver`, which
does not tell it), that of the interface (the rest of `compute()` and the
reading of the solution: the `Modification` and the calls of the library
that change and set up its model, which can do real work, e.g., a
factorization) and that of the changes of the master by the tester. With
`-P 1 -w 4:3,72:5,16:10` the centre moves with probability 1/3 in each
round, t and the level change with 1/5 and the box with 1/10, so that the
changes happen alone and together in all their combinations.
`MPBSolvers-paper.txt` is the list for that comparison, the `Solver` of
`MPBSolvers.txt` on 1 thread with `BDMinQuadSolver` first, which solves
both forms at once, so that `-o 2-12` leaves it out of the dual form.

`batch` sweeps all these axes, with short cuts (4 variables, 20 cuts) and
long ones (100 variables, 5 cuts) and with one component or five, one seed
each, the four stabilizations on the primal and on the dual master problems,
the latter also with the lazy reference of tolerance 1 (576 cases); it
compares the `Solver` of the file of its second argument, `MPBSolvers.txt`
by default, and the CI gives it `MPBSolvers-ci.txt`, the reference with
`DAQPMILPSolver` and `BDMinQuadSolver`, since all the backends on all the
sweep take hours. It then runs the primal master problems, proximal, doubly
stabilized and with the trust region, with each eps of `cutoffs` (by
default 0, 1e-3, 1 and 100) given as `-i`, as `-u` and as both, by the
`Solver` of `MPBSolvers-cut.txt`, whose `GRBMILPSolver` stops at the upper
cutoff of a linear master problem with no point (1728 cases more), and the
primal master problems with `-p 1` and a linear part, with each
stabilization, with and without the lower bounds of the components, the
global one and the box (128 cases more); last, the primal and the dual
master problems with no stabilization, bounded by the box on all the
variables, which `BDMinQuadSolver` needs with no quadratic term (64 cases
more).
`batch-bdmq`, also in the CI, runs `-C 0` on `MPBSolvers-ci.txt` as a
bundle method would (the bundle growing in every round, `-W 2`, and with
`-P 1` the centre moved with probability 1/3, t and the level 1/5, the
box, the bounds, the linear part and the variables 1/10), on three small
shapes, the four stabilizations on both forms and four profiles of the
data (lower bounds, flat cuts, the boxes of `-x 22`, `-x 31` and `-x 2`,
linear part, few and many vertical rows, the latter the feasibility cuts
of `-f 20`, with the pairs of `-y`, global lower bound, empty level sets,
on the primal form only, variables added and removed), and no
stabilization on a full box, with seeds from 0 (102 cases).
`batch-grid` runs the grid of the comparison of the `Solver` of
`MPBSolvers-paper.txt` with `-C 0` and no time limit, 200 rounds of a
bundle growing from 2 cuts per component: the shapes N:K of `shapes`
(10:1, 100:1, 100:10, 1000:1, 1000:10 by default), the proximal, level,
doubly stabilized and trust region masters on both forms, the boxes
none, `-x 22` and `-x 31`, the bounds none and those of the components
with the global one, the empty level sets of `-I 0.4` with the level, and
the constraints none, few (`-V 0.1`) and many (`-V 0.5`), i.e., the
feasibility cuts of `-f 20` with the pairs of `-y 0.05`, then no
stabilization on the full box, over the seeds 0, 1 and 2; by default
without `BDMinQuadSolver` (`-o 2-12`), i.e., 1170 cases per form. With
`outdir` set, each case writes its output and exit code there, the
grid can be resumed, and copies of `batch-grid` on the same `outdir`
share its cases; `grid-summary.py <outdir> [<prefix>]` then gives,
for each `Solver` and form, in each class of master problems (the
stabilization, the box, the bounds and the constraints, also merged
along each of them), the masters certified and failed, the empty ones
told and untold, the time of the solver and of the interface, and the
exponents a_N and a_K of the growth of the time, the least-squares fit of
log T = c + a_N log N + a_K log K over the shapes, with T extrapolated to
N = 10000 and K = 100 (also as CSV files with a prefix).
`batch-qp`, also in the CI, compares
all the backends of `MPBSolvers.txt` on a smaller sweep: the four
stabilizations on the primal and on the dual master problems of one
component with short cuts, with and without lower bounds and box, no
linear part and no vertical row, 3 rounds (24 cases). `batch-long` runs the
sweep of `batch` on larger master problems (up to 1000 variables or 200
cuts), over 5 seeds and 50 rounds, and also over the scales of t (from
1e-4 to 1e6) and the empty level sets of `-I`, to be run by hand. With
`verbose=2` the batteries show the whole output of the tester, which ends
each case with the time of the solves of each `Solver`, followed by a line
`<Solver> phases:` for each `:MILPSolver` with that time split as
`MILPSolver::get_phase_time()` does (`compute()`, its model,
`guts_of_compute()`, the setup and the solve of the library of the
back-end, the reading of the solution) and the time of the interface
between the `Block` and the back-end; with `verbose=3` also a line
`time <round> <Solver> <s> <status>` for each solve and one
`bundle <round> <cuts> <old>` with the cuts of the master problem and the
old ones of `-W` (the round -1 is the start), and a line
`<Solver> split:` with the time of the first solve and that of the
re-solves, their number and mean; without it, a case that fails shows
its first rounds that failed, with the distance of each `Solver` that
differs in the step from the step of the reference.

A makefile is also provided that builds the executable including the
`MILPSolver` and `BDMinQuadSolver` modules (and, obviously, the core SMS++
library).

## Authors

- **Donato Meoli**  
  Dipartimento di Informatica  
  Università di Pisa

## License

This code is provided free of charge under the [GNU Lesser General Public
License version 3.0](https://opensource.org/licenses/lgpl-3.0.html) -
see the [LICENSE](LICENSE) file for details.
