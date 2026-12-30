# test/SingleFlowDCRBlock

A tester of `SingleFlowDCRBlock`, the `Block` for single-flow
Delay-Constrained Routing (DCR) problems: routing one flow on a network at
minimum cost, reserving on each arc it uses a rate large enough for the
worst-case end-to-end delay, as given by a network-calculus formula, to
meet the deadline of the flow.

The instance is built at random around a source-sink path, every arc of
which is given enough capacity that the path meets the deadline: the
instance is therefore always feasible and its optimum finite, whatever the
size and the seed. The deadline is the delay of that path when each of its
arcs reserves its whole capacity, times the "tightness" `-t`: at `-t 1.05`
few routings meet it and the delay constraint is what decides the solution,
while at `-t 4` the deadline is loose and the problem is close to a plain
min-cost path.

The instance is then solved by every `Solver` that the `BlockSolverConfig`
registers to it, and what they answer is cross-checked: a `:MILPSolver`,
which solves the formulation that the `BlockConfig` asked the `Block` to
build, and the `SingleFlowDCRBendersSolver`, which ignores the abstract
representation altogether and works on the "physical" data through its
Benders-with-nested-Lagrangian scheme. Two formulations of the (nonlinear)
burst-delay terms are available:

- the "SOCP" one (`DCRCfg-socp.txt`), in which the two rotated cones are
  explicitly constructed: it is the exact formulation of the problem, and
  it needs a `:MILPSolver` that copes with conic constraints (`BSPar.txt`);

- the "P/C" one (`DCRCfg-pc.txt`), in which the cones are outer-approximated
  by dynamically separated linear cuts: every `:MILPSolver` solves it
  (`BSPar-pc.txt`), but until all the violated cuts have been separated it
  is a relaxation of the DCR problem, which is why the batch that uses it
  declares the `:MILPSolver` to be solving a relaxation (`-R r,`).

On top of the values, the `Solution` that each `Solver` produces is
checked: the routing and the reserved rates it carries must satisfy the
constraints of the DCR problem, which `SingleFlowDCRBlock::is_sol_feasible()`
answers without looking at the `Variable` of the `Block` at all, and the
cost they give must be the value the `Solver` declares. The `Variable` are
deliberately scrambled before asking for the `Solution`, so that a `Solver`
that builds it out of them rather than out of its own data structures is
caught.

The usage of the executable is the following:

       ./SingleFlowDCRBlock_test [options] [<file>]
       -B, --blockcfg <file>   BlockConfig file
       -S, --solvercfg <file>  BlockSolverConfig file
       -n, --nodes <n>      nodes of the random instance [10]
       -m, --arcs <m>       arcs of the random instance [30]
       -e, --seed <n>       seed of the random instance [1]
       -t, --tightness <t>  deadline over the delay of the guaranteed
                            path, >= 1 [1.2]

plus the options that every SMS++ tester understands (`--help` lists them
all). If a `<file>` is given, the `SingleFlowDCRBlock` is de-serialized out
of that netCDF file instead of being generated.

Four batch files are provided: `batch`, sweeping a range of network sizes,
tightnesses and seeds of the random instances, each in both formulations in
one run with `-F DCRForm.txt`, whose formulations carry their own
`BlockSolverConfig` and say which of their `Solver` solve a relaxation, so
that the copies are compared with each other as well; `batch-instances`,
which runs both formulations in the same way on the instances of the
module, i.e., on 10 flows of each
of 307 real and random networks (see `data/README.md` in
`SingleFlowDCRBlock`, whose build downloads them), except the SOCP one on
the 107 instances where Gurobi does not solve it with each of three
numerical focus settings (0, 2 and 3) or with its 4 threads, or gives a
bound above the optimum, listed
with the reason in `socp-unstable.txt`, and on the one where it takes
longer than ten minutes; and `batch-instances-cplex`, which solves the
SOCP formulation of those 107 with CPLEX (`BSPar-cpx.txt`), and which
the build adds only when CPLEX is available; and `batch-instances-bx`,
which compares the `Solver` of `BSPar.txt` with a `BranchAndXSolver`
whose nodes are solved by the
`SFDCRBRelaxationSolver` (`BSPar-BX.txt`, `BXCfg.txt` and
`InnerBSCfg-BX.txt`) on the SOCP formulation of the same instances, and
which the build adds only when it has the `BranchAndXSolver` and the
`SingleFlowDCRBlock` in it has the `SFDCRBRelaxationSolver`. All of them passing is a good sign that no regression has been
made in the tested modules.

## Single-path RaBAX versus Gurobi

The current solver follows the PDF's **single simple source-to-sink path**
problem. Every branching operation creates `x[a+]=0` and `x[a-]=0` for two
**different outgoing arcs of the same vertex**. No branch fixes an arc to one.
This disjunction covers simple paths even when the physical graph is cyclic.
The Block itself now enforces this domain too: physical feasibility excludes
selected cycles and its abstract formulation has continuous node orders and
MTZ rows. Thus signed routing coefficients cannot silently change the Block
into a path-plus-circulations problem. Orders are reconstructed when a
`DCRSolution` is written; original input files need no conversion.
The old `x=0 / x=1` fallback has been removed; deprecated `intRoutingFallback`
accepts only zero and rejects one with an explicit diagnostic.

Use the existing `batches/batch-subsolver-rabax` entry point for all exported
PPH inputs. It delegates to `batch-compare-new-sfdcr-gurobi`, sharing the same
runner, build, BlockSolverConfig files and logging. Its default archive is
`log/subsolver-rabax/<timestamp>/`. The old positional executable/log arguments
are replaced by the common runner options. From the project root:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-rabax build
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-rabax --plan
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-rabax --background --jobs 8
```

The default input directory is `SingleFlowDCRBlock/data/subsolver_comparison`;
all 29107 original NetCDF exports are selected, excluding AppleDouble metadata.
`--data PATH` selects another input root; repeatable `--pattern` filters and
`--limit N` select a subset without changing the execution procedure.
`--output-root PATH` can override the default archive. The background launcher
prints its PID and console path; the console prints `RUN_DIRECTORY`.

For every selected input the same nightly-style procedure is used:

1. A global quick pass runs independent DFS, BestFirst and Gurobi processes.
2. After every input has completed that pass, valid unresolved DFS/BestFirst
   results receive a global refine pass. Gurobi uses unlimited time; the uniform
   numerical-validation retry policy below applies when needed.
3. Each solver uses one thread. `--jobs` parallelizes input instances, while
   the three solver processes of each instance are sequential and rotated.

Default RaBAX budgets are 60 seconds / 5 seconds per node in quick, and
300 / 10 in refine. Solve times accumulate over both attempts. There is no
campaign deadline or process watchdog on Gurobi. There are no separate
critical/focus/full execution modes.

The native Gurobi model now includes degree constraints and continuous
MTZ topological orders, so a selected routing is one simple path and cannot
contain disconnected or attached cycles. Both solvers' incumbents are
independently checked for that same condition. `routing_model=single_simple_path`
is recorded in results and metadata. **Earlier reports using binary flows with
circulations are historical and are not directly comparable**, particularly
when exported `XCost` values are negative. Original input files are unchanged.

Reuse these configurations in `compare/`:

- `BSPar.txt`: one BranchAndXSolver;
- `BXCfg-DFS.txt` / `BXCfg-BestFirst.txt`: own sequential explorer, one thread;
- `InnerBSCfg.txt`: SFDCRBRelaxationSolver, bound inheritance, 8 initial cuts,
  ceiling 32, 600 shared refinement splits, `intRoutingFallback=0`;
- `Gurobi.prm`: the existing numerical parameters, one thread and unlimited time.

`intInitialCuts` and `intMaxCuts` both use zero for unlimited. Their effective
initial value is their minimum with zero treated as infinity. More master cuts
are tried only when the node is open, the budget is exhausted and a usable
master pair is missing; resumption keeps the same cuts and partition. At the
user ceiling, ordinary graph searches can provide two alternative paths and
**the same two-closure disjunction**. No mandatory-arc path problem is solved.
`--initial-cuts N --max-cuts N` only override a frozen copy of the config.

The topological pair is obtained by finding one s-t path and searching again
with one of its arcs removed. A different simple path must omit some arc of
the first. If none exists, the path is unique even if other graph components
contain cycles; the certified convex rate solver then handles that path
immediately. A missing pair or a numerical residual gap is never declared
optimal just because local master paths coincide.

Capacity and binary balance propagation remain generic preprocessing.
Implied ones are observations used for checking, not additional restrictions
or rewards installed in the shortest-path oracle. Inherited independent
interval bounds remain on the original objective scale; matching undo restores
the parent's state and model notifications invalidate it. Compatible parent
primal paths can be reused; only a certified closed gap or cutoff skips the
oracle. Primal polishing restores the global certificate even on interruption.

Adaptive rounds reuse the envelope and same-node point samples. The unified
master shares one refinement allowance across the node: 600 splits in the
template and a 1-second tranche by default, subject to the whole-node deadline.
The legacy diagnostic refinement additionally limits each call to 200 splits. Both tree strategies keep the same gap tolerances, 1e-6 absolute and
relative. No lower bound is clamped to an incumbent.

The PDF audit also corrected a capacity-boundary initialization stall: if
interpolation stops advancing, BenBound tests the right endpoint explicitly.
Inconsistent endpoint evaluations return an uncertified status. Abstract
capacity changes update the actual rate links, delay row and minimum-rate
big-M rows; compact NetCDF zero-delay vectors are supported. The abstract
indicator formulation requires finite positive capacities, which are checked
before it is constructed.

Some statements in `RaBAX4SFDCR.pdf` need qualification. On pages 2, 5 and 12,
an affine lambda cut belongs to a **fixed path and fixed rate vector**.
Reoptimizing continuous rates produces a curved value function even for one
path, so finitely many paths do not prove finite exact line-search termination.
The boundary beta=0 is feasible (page 5). Coincident paths or lambda=0 at one
r_min close a node only if the global lower bound also certifies the gap;
the code checks that condition. Page 4's r_min model is the **upper** envelope
of its lower cuts. Lambda majorants require the surviving-path filter; they
are not the unconditional inherited r_min lower cuts (page 16).

`intNodeReopt=1` with `intReoptStrategy=1/2` uses ONE persistent certified master for point selection,
lower bounds, stopping and branching preparation. The legacy BenBound outer
search and its initialization are not run; BenBound supplies the original-flow
point oracle. Children inherit the full covering partition, affine cut chains,
interval bounds, minimizers and still-valid fathoming flags. Original-flow
samples also retain the defining paths, rates, multipliers and dual upper
values for continuation of the SAME node. Under a restriction their upper
values are invalidated, while all certified lower information survives.
Matching undo restores the parent's complete snapshot, including its samples
and flags; arbitrary reopenings and model changes invalidate it.

A fathomed piece is kept when its certified lower bound still reaches the
current cutoff. A looser cutoff reactivates pieces that no longer meet that
test. Neither a lost parent path nor an old sampled dual upper value can close
a child. Surviving original paths are polished with the true convex rate
problem; their path-specific lower bounds never enter the global master.

New affine minorants are valid on their whole declared interval: arc rate
costs are convex and admit supporting lines; shortest-path distances with
affine costs are concave and admit endpoint chords. Adding a supporting line
to `lambda*burst/r_min` gives a lower cut. The master minimizes the **upper**
envelope of these cuts and retains ancestor cuts when splitting intervals.
The minimum of the upper envelope is found by sorting slopes and constructing
its active hull in O(k log k), with conservative numerical reserves. Every
selected point and node lower bound comes from this same partition. When a
cut moves the minimum at the effort limit, the new minimum is queried before
accepting a branching pair. Unsafe legacy cuts never enter this master.

`intInitialCuts`/`intMaxCuts` bound newly generated AFFINE minorants; inherited
cuts are free. Scalar interval certificates and splitting retain their shared
`intRefineSplits` allowance. At an affine ceiling a split can still obtain
scalar bounds without adding affine cuts. Adaptive rounds continue the same
partition; they never reconstruct it or spend the ceiling afresh. A local
refinement deadline preserves the last complete cover and yields a valid
closing-arc disjunction; the whole-node deadline still propagates.

Lambda restart filters closed paths and rate vectors outside current bounds
and reprices their fixed-rate majorants. The lower envelope of the surviving
lines selects the initial defining pair. The two-cut search then resumes
directly, without an unconditional SPT at zero; a missing sign is supplied by
a real oracle evaluation in the required direction. Only freshly evaluated
slopes bracket the search. At unchanged `r_min`, the parent's multiplier is
tried first when the cached cheapest-rate route does not suggest a feasible
zero-multiplier solution. Intermediate path/rate lines are now also cached;
their bounded quota preserves room for final defining pairs at other rates.
After at most 30 unsuccessful warm passes the regular initialization is used.

A surviving route repriced at the current cheapest arc rates supplies another
fixed-rate majorant without an SPT. If that route is delay-feasible, the actual
zero-multiplier SPT is tried and must confirm optimality before returning.
Cached majorants never become dual lower certificates. A midpoint trial retains
the true maximum of the two-line model for its stopping test. The old optional
`intWarmLambda` hint remains disabled; it is separate from this restart.

The last SPT's forward/backward labels are retained. Arc deletions at unchanged
costs repair the smaller affected subtree with reduced costs. The repair now
uses the surviving-route upper bound and opposite-tree lower distances to
prune labels, and can stop as soon as the target is settled or its old optimal
path survives. Partial trees are explicitly marked inexact; requesting public
forward labels completes the repair or performs a fresh SPT. Changed costs
force a new shortest-path search. Surviving cached routes supply an upper
cutoff; safely scaled backward labels guide the search after costs change.
If no cached route survives, surviving forward/backward tree pieces can supply
a validated detour path. Exact public forward labels are computed lazily when
needed. Only the last oracle's trees are retained alongside the bounded
path/rate pool. Duplicate routes with different rates are mapped once per
reduced graph for cutoff evaluation. A shortest-delay screen rejects certainly
infeasible rate points before the legacy feasibility initialization.

The original-flow component supports a capacity-interval search that proposes
a replacement using shortest delay at capacity. Within each such interval
the graph is fixed, and feasibility is `burst/r_min + minimum_delay <= deadline`.
Closed capacity endpoints are tested separately, so infeasible gaps are not
treated as globally monotone. If another master interval supplies the point,
the interval index moves with it so cuts stay within their validity domain.
The returned candidate is checked by a full oracle solve; absence of a
candidate does not certify infeasibility. The standalone BenBound fallback uses the historical
`isFeasible()` convention correctly: true means infeasible. Unsuccessful
recovery returns uncertified status rather than consuming stale witnesses.

The two outgoing-arc closures and single-simple-path model are unchanged.
A topological branching pair remains a valid additional disjunction, but is
not necessarily the final feasible/infeasible pair of Algorithm 4. Coincident
paths still require a certified global gap before a node is closed.

With `intReoptStrategy=2`, master lower-bound changes update the heap root
incrementally. Fathoming flags are refreshed when the target changes and at
node completion, rather than scanning the partition at every probe. Fixed-path
rate solutions are kept in a bounded cache of 64 routes. Reuse requires the
same model revision, a surviving route, capacity/feasibility checks and a
certified path gap within the current tolerance. These path-specific lower
bounds are restored away after polishing; they never replace the global node
certificate. Expired deadlines are checked before using the cache.

SPT snapshots retain tree children. Forward/reverse adjacency and the arc-ID
translation are reused; boundary seeding and final label checks visit arcs
incident to the affected subtree. The topology translation and unchanged-cost
validation still require a scan when their inputs change, and tree-vector work
remains O(n): this is not a claim that the entire call costs only O(|E(S)|).

`intSPTSearch=1` enables two simultaneous Dijkstra frontiers with a meeting
vertex, a surviving-route upper bound and conservative stopping arithmetic,
inside adaptive strategy 2. Zero-cost ties are supported and cycles in a
concatenated witness are erased. Negative current costs use the existing
label-correcting fallback. Public exact forward labels remain lazy.
`intSPTSearch=0` retains the previous cutoff/A* search.

`intDualConfirmations=N` implements the extra midpoint confirmations of
Algorithm 1 after the model gap closes with a non-tight delay slope and a
fresh multiplier bracket still wide enough. Zero disables these extra trials
(default); 2 enables up to two confirmations per dual solve. The maximum of
the majorant remains the stopping upper bound even when the trial is its
midpoint. The mathematical qualifications above still apply: continuous rate
minimization is not piecewise linear in lambda, and a local dual result does
not itself close a global primal gap.

Cached branching witnesses are tested transactionally: a rejected candidate
cannot overwrite an already validated pair. This fixes five native failures
found by the completed December 7 campaign; the five inputs are retained in
the follow-up regression pilot, with both tree strategies and Gurobi.

Every new launch starts its own instance counter at zero. `attempted` and
`instances N/total` count unique input paths within that run only; strategies,
repetitions, Gurobi retries and the refine pass do not add instances. A separate
`phase_attempt` counter describes quick/refine work. Counts from different
campaigns must never be added together as distinct inputs.

Logs are separated by input network, event, PPH source, iteration/call and
attempt (`dfs-quick`, `dfs-refine`, `bestfirst-quick`, `bestfirst-refine`,
`gurobi`). Every attempt has `solver.log`, native logs, stdout/stderr and its
private configuration. RaBAX adds `relaxation.log` and `tree.csv`; Gurobi saves
`effective.prm` and `scaled.mps`. `summary.json`, `progress.log` and
`events.jsonl` show live progress; final CSV/JSONL snapshots contain one row per
input. Executable, libraries, source hashes and configuration are frozen per run.
Gurobi starts with the historically more stable `BarQCPConvTol=1e-10`.
After all primary solves for an input, a numerical/invalid result or a bound
incompatible with a verified solution triggers the same retry procedure for
every input: `Gurobi-retry-1.prm` overlays `1e-11`, then
`Gurobi-retry-2.prm` overlays `1e-12` if still necessary. Certified feasible
and compatible results stop retries; certified infeasibility is retained unless
refuted by a witness. Each attempt stays unlimited and uses one thread.
No instance names or special numerical-case presets control this procedure.

Gurobi `NUMERIC`, `SUBOPTIMAL` and `INF_OR_UNBD` terminations do not certify
their reported lower bound: native results set `bound_certified=false` and
retain the raw value for diagnostics. `uncertified_bound_conflicts` counts
incompatibilities of those raw values separately from `bound_conflicts` between
certificates. Verified incumbents can still serve as feasibility witnesses;
these runs cannot contribute a closed comparison or a speedup. Live summaries
refresh once per second; every instance is still recorded in `events.jsonl`.
Retries have separate `gurobi-retry-N` directories. The selected result retains
all `attempt_results`, `attempt_logs`, native statuses and numerical warnings.
Gurobi comparison times sum **all** attempts, including failed ones. A failed
retry cannot reselect an incompatible earlier "optimal" bound.

`[branch] close arc A / arc B source=master|topology` records the actual
zero/zero decision. `[cut_round]` and `[node_profile]` report cumulative actual
cuts, `[adaptive_cuts]` explains increases, `[flow_presolve]` reports derived
zeros/ones, and `[routing_presolve] reason=unique_path_rates` identifies direct
rate solves. In the unified master, `benbound_s` retains its historical field
name and measures the complete master work. Separate `refine_s` work applies
only to the legacy diagnostic implementation (`intNodeReopt 0`).

Temporary development and smoke-test logs were removed after consolidating
their summaries, metadata and small result tables in `log/validation-history.json`.
`log/cleanup-report.json` lists the removed paths and recovered space. Complete
benchmark campaigns, numerical diagnoses, optimization benchmarks, legacy
notebook inputs and the latest validation summaries are retained.

In each attempt's `relaxation.log`, `[cut_round]` reports `cuts_added` for
the tranche and `cuts_total` accumulated across tranches of the same node
(`run`). `round=0` is the initial solve; later rounds resume the master.
`[adaptive_cuts] cuts=N` shows the count before an increase;
`[node_profile] cuts=N` is the final per-node total, including partial work on
timeout. With the unified master, counts include every explicitly constructed
certified affine cut from point and interval oracles. Inherited cuts and
scalar interval bounds do not consume this budget; interval solves and splits
have separate counters. A node closed by inherited certificates generates zero
new cuts. `[master_tranche_end]` records a local time limit while retaining the
covering partition. Legacy tranches can report `completed=0` when interrupted.

Its nightly-style defaults are 60 seconds per instance / 5 per node,
then, after all quick attempts finish, a fresh 300-second / 10-second attempt
for valid cases still open. These budgets
apply independently to each RABaX strategy. Both attempt times are accumulated
separately in the reported DFS and BestFirst solve times. `--seconds`,
`--node-seconds`, `--refine-seconds` and `--refine-node-seconds` customize
the common budgets for every selected input. Gurobi has unlimited time on every attempt, without a process watchdog
or campaign deadline. Explicit SIGINT/SIGTERM stops dispatch and active jobs.

`--accuracy E` sets the same absolute/relative objective tolerance for both
RaBAX strategies and native Gurobi. Gurobi's absolute gap is converted to the
scaled model units. `--relaxation-accuracy E` sets the SFDCR node tolerance.
For the MFDCR oracle settings use `--accuracy 1e-8
--relaxation-accuracy 1e-10 --refine-stall 4`. The native result records the
effective objective tolerances and checks closure against them. Physical
feasibility checks and numerical retry parameters remain the same.

Gurobi uses the native C API and the same single-simple-path SOCP constraints,
including flow conservation, degree and MTZ path constraints, both rate/routing links, minimum-rate links,
the delay sum and the rotated cones. This dedicated driver generates its
scaled formulation directly; it does not use the older `GRBMILPSolver`
configuration. The input NetCDF and the SFDCR problem remain unchanged.
The substitutions are `r=10000*r_hat`, `r_min=10000*r_min_hat`,
`theta=10*theta_hat`, and `theta_min=10*theta_min_hat`. The objective is divided
by 100000, and constraints are normalized by the largest coefficient/RHS
magnitude (at least 1). All results are converted back to original units.
Finite positive capacities are required; unsupported inputs are reported as
errors, rather than converted to another problem.

`compare/Gurobi.prm` sets Threads=1, IntegralityFocus=1, IntFeasTol=1e-9,
NumericFocus=2, ScaleFlag=2, FeasibilityTol=1e-9, OptimalityTol=1e-9,
BarQCPConvTol=1e-10 and MIPGap=1e-6. MIPGapAbs=1e-11 corresponds to 1e-6
in original objective units, which matters near zero. These settings and
explicit model scaling follow the [Gurobi numerical guidelines](https://docs.gurobi.com/projects/optimizer/en/current/concepts/numericguide/numeric_parameters.html);
they cannot guarantee numerical correctness for every input.

The paired parameter check in `log/gurobi-parameters/20261203-historical-0th4hynf/`
used the current path model and original inputs. On all 679 previously failed
Gurobi inputs, restoring `1e-10` recovered 651. With the uniform retry policy,
the 735-input validation (failed cases plus numerical regressions and successful
controls) closed 707 three-way comparisons, with zero certified-bound conflicts
and no logging failures. The 28 remaining Gurobi failures stay explicitly invalid.
The former `germany50_4/iter1_call109` conflict is recovered by the `1e-11` retry.

Preview the entire campaign, without creating output or checking the license:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-compare-new-sfdcr-gurobi --jobs 8 --plan
```

The saved list of 14 numerical regression cases is used only to label
results (`critical_case`); those inputs follow the same procedure as all others.

Launch all exported PPH subproblems in the background:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-compare-new-sfdcr-gurobi --background --jobs 8
```

`--pattern` (repeatable), `--limit`, `--data` and `--output-root` select inputs
and destinations. `--data SingleFlowDCRBlock/data/nc4/single` selects the
ordinary networks instead. A new run directory is always created under
`log/comparison-new-sfdcr-gurobi`. The executable, three SMS++ module libraries,
native Gurobi library, configurations, source hashes and input hashes are
frozen for that run. Rebuilding later does not change an ongoing campaign.
The runner rejects a stale executable for the changed SFDCR sources.

`results.csv` and `results.jsonl` are atomically refreshed at the end of each
pass, with one latest row per input. They contain three-way timings, statuses, bounds,
costs, feasibility, node counts, attempt counts and conflicts. `critical_case`
maps the original diagnostic numbering 1–13; case 14 is germany50_4
`iter1_call109`. Per-attempt directories retain
stdout/stderr, tree and relaxation profiles, decoded routing/rates, Gurobi's
native log, effective parameters and the scaled MPS. Solve time measures
`compute()` or `GRBoptimize()`; setup, total driver time and process wall time
are recorded separately. The columns are prefixed `dfs_`, `bestfirst_` and
`gurobi_`; speedups against Gurobi are separate for DFS and BestFirst.
All three pairs of bound intervals are checked, including DFS against BestFirst.
`all_closed` means all three variants closed their gaps and passed validation.
A speedup is reported only for a closed, validated pair and with no detected
bound conflict among any of the three variants.

All three solver directories expose a live `solver.log` link: for Gurobi it points
to `gurobi.log`; for RABaX it points to `sfdcr.log`, containing start settings,
the global node summary and the final status, bounds and feasibility checks.
RABaX's detailed node work remains in `tree.csv` and `relaxation.log`, separately
for `dfs-quick`, `dfs-refine`, `bestfirst-quick` and `bestfirst-refine` attempts.
The RABaX log and JSON result identify the actual strategy selected by the driver.
`stdout.log` and `stderr.log` are always
retained, including errors. A per-attempt `logs.json` records file sizes and
checks completeness; a missing required log prevents a successful comparison.
`results.csv` includes log paths and `logging_ok` for each of the three variants, while the
campaign's `progress.log` records pass boundaries and completion counts, even
in foreground mode. `events.jsonl` streams every completed quick/refine result;
`summary.json` and per-input `comparison.json` update during the passes.

The common independent checker uses original units, checks routing integrality
to 1e-9, balances to 1e-8, capacity/rate links to 1e-8 relative to capacity,
and delay to 1e-8 relative to the deadline. It also checks rounded binary
routing without clipping or repairing rates. Exact bound separation is saved;
separation above `max(1e-6,1e-8*max(1,abs(bounds),abs(feasible costs)))` is flagged
as a conflict. A feasible witness also flags a contradictory infeasibility
claim. No reported bound is replaced by an incumbent.

Result-contract tests, without a Gurobi license:

```bash
python3 tests/SingleFlowDCRBlock/compare/test_comparison.py
```

## Select the reoptimization strategy

The shared `compare/InnerBSCfg.txt` sets `intNodeReopt 1` and
`intReoptStrategy 2`, `intSPTSearch 1` and `intDualConfirmations 0`. The first selects the outer bounding strategy:

| Value | Strategy |
| --- | --- |
| 0 | Legacy BenBound outer search plus independent certified interval bounds; validated lambda/SPT restart remains enabled. |
| 1 | Original unified certified master, for controlled regression comparisons. |
| 2 | Adaptive unified certified master (default): widest-path capacity domain, best same-node dual upper witness, balanced splits at candidates/capacities, and tolerance-scaled cumulative progress checks. |

`intNodeReopt 0` separately disables the acceleration and selects the legacy
diagnostic implementation. All modes preserve the simple-path model and
zero/zero branching. Cut limits retain their meaning (zero is unlimited);
`intRefineSplits` is a maximum, not a required amount of work. Adaptive
stagnation counts splits until their cumulative lower-bound improvement
exceeds the configured absolute/relative solution tolerance. Effort stopping
never certifies optimality: the current covering certificates are retained
and the two-closure disjunction continues the tree.

Use the existing batch for every strategy, without editing the shared config:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-rabax --background --jobs 32 --reopt-strategy 2
```

Use `--refine-stall N`, `--spt-search 0/1` and `--dual-confirmations N` to override the additional
parameters through the same batch. The overrides are applied to the frozen BSC,
recorded as `reopt_strategy`, `refine_stall`, `spt_search`, `dual_confirmations` in
metadata, and logged per node as `reopt_strategy=N`. Use `0` or `1` for the
other strategies. The same DFS/BestFirst/Gurobi scheduling, budgets and logs
apply to all modes. `intRefineStall` is explicitly 16 in the shared BSC
(the previous implicit default); `--refine-stall 4` changes only the frozen
copy. The lower threshold was checked on all Germany50/India35 exports; it
is an optional tuning choice, not a network-specific mode or a changed global
default. Cached dual upper witnesses are valid only in the same
node; restrictions clear them and undo restores the parent's samples. Domain
restriction preserves inherited lower certificates and does not change inputs.

## Parent-to-child reoptimization

`SFDCRBRelaxationSolver` enables `intInheritBounds=1` by default. Restrictions
inherit the parent's independently certified interval partition; the weakest
inherited leaves are re-evaluated before further splitting. Stack-order undo
restores the parent's state, while model notifications and arbitrary reopenings
invalidate certificates that may no longer hold. Compatible verified primal
paths can also be reused as candidates. A certified closed gap or cutoff
skips the oracle; otherwise the node still uses the two-closure disjunction.
The profiles report `inherited_intervals`, `interval_refreshes`, `reused_primal`
and the reason `inherited_gap_closed`.

The common configurations also set `intNodeReopt 1` and `intReoptStrategy 2`. Profiles report per-compute
`inherited_master_intervals`, `lambda_restarts`, `interval_lambda_restarts`,
`spt_repair_forward`, `spt_repair_backward`, `spt_cutoffs`, `spt_tree_builds`,
`spt_detours`, `feasibility_checks`, `feasibility_rejections` and
`certified_affine_cuts`. In the unified master, `cuts`/`cuts_added` count these
explicit affine cuts; the legacy diagnostic implementation counts its Benders
cuts separately. Additional counters are `unified_master`, `master_steps`,
`master_reused_samples`, `retained_fathomed` and `reactivated_intervals`.
`master_rmin` is the certified master minimizer; `sample_rmin` is the last
original-flow point queried. `inherited_master_intervals` counts the complete
retained partition. Restrictions invalidate parent point samples, preserve
valid lower certificates, and retain fathoming flags only while their bounds
still meet the current cutoff. Undo restores the complete parent state.
`intNodeReopt 0` is available for controlled comparisons with the previous node
implementation; the batch,
selection policy, budgets and logging procedure are the same.

Further per-compute counters are `rate_cache_hits`, `rate_cache_misses`,
`master_heap_updates`, `bidirectional_searches`, `dual_confirmations`,
`lambda_cache_models`, `lambda_without_zero`,
`lambda_warm_fallbacks`, `lambda_intermediate_cuts`, `lambda_floor_cuts`,
`spt_partial_repairs`, `spt_repair_pruned`, `rate_recoveries`,
`rate_capacity_candidates`, `rate_relocations` and `rate_grid_probes`.
They distinguish saved zero-multiplier evaluations, newly generated lambda
majorants, pruning inside repair, and capacity-based recovery from grid work.

For a paired serial timing experiment on an existing pilot containing
`comparison.csv` and `NN/baseline/*.txt`, run from the project root:

```bash
python3 tests/SingleFlowDCRBlock/benchmark_node_reoptimization.py \
  --exe build-sfdcr-overnight/SingleFlowDCRBlock_rabax_replay \
  --pilot tests/SingleFlowDCRBlock/log/interval-diagnostics/20261130T145538Z-reopt-pilot-1ajtihk6 \
  --data SingleFlowDCRBlock/data/subsolver_comparison \
  --output tests/SingleFlowDCRBlock/log/node-reoptimization-new \
  --repetitions 3
```

The output directory must be new. The script uses the same executable and
configurations with `intInheritBounds=0/1`, alternates their order, records
source/library hashes, checks unchanged inputs and feasibility, and checks
compatibility of the certified intervals. `sum_median_seconds` is the sum of
the per-case median solve times. Profile totals cover all repetitions. These
results describe the selected pilot, rather than the full benchmark suite.

## MultiFlowDCRBlock_test

A tester of `MultiFlowDCRBlock`, the `Block` of the multi-flow DCR problem:
a set of flows, each of which is a `SingleFlowDCRBlock`, tied by the
capacity of the arcs they share. The instance is read out of a netCDF file,
and it is solved by every `Solver` that the `BlockSolverConfig` registers to
it, cross-checked as above:

- a `:MILPSolver` on the formulation that holds all the flows, each in the
  SOCP one (the default), which gives the optimum;

- the `LagrangianDualSolver`, which relaxes the mutual capacity constraints
  and solves each flow on its own (`LDCfg.txt`), by the
  `SingleFlowDCRBendersSolver` (`BSPar-multi.txt`, with
  `DCRBSCfg-benders.txt` for the flows), by the same with its cuts reused
  across the calls (`BSPar-multi-reuse.txt`, with `DCRBSCfg-reuse.txt`) or
  with the warm start of its multiplier (`BSPar-multi-warm.txt`, with
  `DCRBSCfg-warm.txt`), or by a `:MILPSolver`
  (`BSPar-multi-milp.txt`, with `DCRBSCfg-milp.txt`). The Lagrangian dual is
  not tight in general, and the bound is lower with the
  `SingleFlowDCRBendersSolver`, which stops on its own criterion, hence the
  batch declares the `LagrangianDualSolver` a relaxation (`-R ,r`).

The `LagrangianDualSolver` are separate configurations rather than rows of
one: without copies of the flows the `Solver` of one would reach the other,
and a `SingleFlowDCRBlock` cannot be copied yet. The batch file in
`batches-multiflow` runs all of them on the instances of the module with
the first 1 to 5 flows of each network of garr, sndlib and waxman and with
the first 1 and 2 of each network of topo (with 1 flow the mutual capacity
of an arc is its own, so that the dual is the flow itself); the waxman
networks of 400 nodes and more are left out, an instance taking longer than
ten minutes there. The tester and its batch are built only if the
`LagrangianDualSolver` and the `BundleSolver` are.

The `ComputeConfig` of a `:MILPSolver` is `MILPCfg.txt`, and Gurobi reads
it through `GRBCfg.txt`, which adds a numerical focus of 2: without it the
barrier stops short of the optimum of the SOCP formulation on some
instances of the module, with a "Numeric error" or with a value a little
below the optimum.

A makefile is also provided that builds `SingleFlowDCRBlock_test` including
the `SingleFlowDCRBlock` and `MILPSolver` modules and all their dependencies
(hence, obviously, the core SMS++ library).

## Gurobi-only exported subproblems, one thread and unlimited time

Existing archives from this standalone historical workflow used the binary-flow
SOCP, which could include circulations. Rebuilding the current Block adds its
path-order constraints; it does not retroactively change old binaries or logs.
For current RaBAX/Gurobi comparisons use `batch-subsolver-rabax` above; do not
mix these legacy results with the corrected path comparison.

`batches/batch-subsolver-gurobi-1t` runs only **GRBMILPSolver**, using the
exact SOCP formulation, on the same 29107 exported PPH inputs as
`batch-subsolver-rabax` under
`SingleFlowDCRBlock/data/subsolver_comparison`. It reads the original
NetCDF directly, including root-level exports: no conversion, rounding,
XCost changes or input writes are performed.

Configurations are in `gurobi-only/BSPar.txt` and `gurobi-only/GRBCfg.txt`.
Each optimization has **Threads=1**, NumericFocus=2 and MIPGap=1e-6.
`dblMaxTime=1e100` is Gurobi's `GRB_INFINITY` value, i.e. unlimited TimeLimit.
There are **no per-instance watchdogs, campaign deadlines or automatic
budget reductions**. Completion time is not bounded. An explicit SIGTERM
requests an orderly stop; low disk space stops new dispatch without
imposing an optimization time limit on active jobs.

Build the small, coherent Release tree from the project root:

```bash
cmake -S tests/SingleFlowDCRBlock/gurobi-only -B build-sfdcr-gurobi \
  -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_SOURCE_DIR_FASTFLOW="$PWD/build/_deps/fastflow-src"
cmake --build build-sfdcr-gurobi --target SingleFlowDCRBlock_gurobi_test -j 8
```

This builds only core SMS++, SingleFlowDCRBlock and MILPSolver with the
Gurobi backend. Other backends and BranchAndXSolver are not linked. The
FastFlow option reuses the existing checkout; omit it if unavailable.
`patchelf` is required by the runner and is available on the current host.

Check the license before launching a large campaign:

```bash
build-sfdcr-gurobi/SingleFlowDCRBlock_gurobi_test --check-license
```

The runner repeats this single license check in the frozen runtime. If it
fails (for example `10009: HostID mismatch`), it aborts before dispatching
any input and saves `license-check.log`, `summary.json` and `not_run.csv`.
Use a license valid for the host/environment before launching the tests.
No optimization timeout is introduced by this preflight.

Preview the dataset and parameters, without obtaining a license or solving:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-gurobi-1t --plan --jobs 16
```

A short foreground smoke test, still without any time limit:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-gurobi-1t \
  --pattern 'subsolver_comparison/janos-us_8/event1/PPH_benders/iter1_call51.nc4' \
  --pattern 'subsolver_comparison/india35_2/event1/PPH_benders/iter0_call3.nc4' \
  --jobs 2
```

Start the full dataset in the background:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-subsolver-gurobi-1t --background --jobs 16
```

`--jobs` controls independent instances, each with one Gurobi thread.
The initial default is sixteen processes on this large shared host; it is
not a measured Gurobi optimum. `--jobs 32` is supported, and a meaningful
throughput comparison requires a working license and the same input set.
A higher job count does not guarantee a shorter batch runtime.
The launcher uses nohup and prints PID, a unique console path and a stop
command. It can survive an SSH disconnect under normal server policy.

Each invocation creates a fresh directory under
`tests/SingleFlowDCRBlock/log/subsolver-gurobi-1t-unlimited/`. The executable,
SMS++ libraries and Gurobi native library are frozen under `runtime/`;
absolute Gurobi dependencies are adjusted only in these private ELF copies
so no old build or original library is modified. Loaded paths and hashes
are saved. Later rebuilding the source tree does not alter the run.

For each input, `instances/subsolver_comparison/<network>/event1/PPH_*/<call>/`
contains `gurobi.log`, `stdout.log`, `stderr.log`, `solver-result.json`,
`result.json`, `command.json` and private copies of the three configuration
files (`BSPar.txt`, `GRBCfg.txt`, `DCRCfg.txt`). No log is reused across
instances or invocations. The input hash is checked before and after each
attempt and compared with `inputs.json`.

The native `gurobi.log` is the detailed optimization log. At the run root,
`results.csv` and `results.jsonl` append each outcome, with full-precision
LB/UB, gap, status, measured solve time, process wall time, actual solver
name, thread count, TimeLimit and verification outcome. `seconds` measures
the tester's solve/report stage; `wall_seconds` also includes process
startup, loading and validation. Gurobi's own runtime is in its native log.
The existing SFDCR tester checks the returned routing/rates and recalculates
its cost including XCost (its feasibility tolerance is 1e-4). `verified`
is the tester verdict, not a new independent reference-optimizer comparison.
`optimal` means the requested optimality tolerance was met.

`summary.json` updates at most every fifteen seconds and at completion;
`progress.log` is current per completion. Numerical failures, verification
failures and nonoptimal statuses are explicit. `not_run.csv` records inputs
left after an explicit interruption or disk-space stop. The batch is
excluded from automatic CTest to avoid starting an unlimited campaign in CI.
Generated build trees and campaign logs are ignored by Git; scripts and
configurations remain versionable.

## Budgeted overnight campaign

`batches/batch-instances-rabax-overnight` uses exactly the same input tree
as `batches/batch-subsolver-rabax`:
`SingleFlowDCRBlock/data/subsolver_comparison`. There are **29107 exported
PPH inputs** in the current dataset, under the nested directory
`subsolver_comparison/<network>/event1/PPH_*/iter*_call*.nc4`.
AppleDouble files and `__MACOSX` directories are excluded, as in the original
batch. This is the reference dataset; the standard `data/nc4/single`
instances used in early smoke/parallelism tests are a different dataset.
Use `--data` only to select an intentional alternative.

The campaign runs BranchAndXSolver with SFDCRBRelaxationSolver, independently
checks its solution and cost, and writes structured results. It does not
run Gurobi or another reference optimizer. Solver accuracy is 1e-6;
the replay's existing feasibility checker uses 1e-5.

From the project root, the dedicated Release build is:

```bash
cmake -S tests/SingleFlowDCRBlock/overnight -B build-sfdcr-overnight \
  -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_SOURCE_DIR_FASTFLOW="$PWD/build/_deps/fastflow-src"
cmake --build build-sfdcr-overnight --target SingleFlowDCRBlock_rabax_replay -j 8
```

This builds the core, BranchAndXSolver and SingleFlowDCRBlock together,
without changing the existing Debug build or downloading instance data.
The FastFlow argument reuses the existing local dependency checkout;
omit it if unavailable and allow CMake to fetch it.

Preview the actual dataset, count and effective budgets without launching:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-instances-rabax-overnight --plan
```

Start the campaign in the background, surviving terminal closure:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-instances-rabax-overnight --background
```

The launcher uses nohup internally and prints PID, a unique console log
and a stop command. That console prints `RUN_DIRECTORY=...`. Follow the
exact console path with `tail -f`; there is no shared `nohup.out`.

Defaults are sixteen independent processes and one B&B thread each.
The quick-pass caps are 60 seconds per instance and 5 seconds per node,
plus a hard watchdog grace of 10 seconds. **The effective instance budget
is automatically reduced to prioritize covering the entire selected set
before the deadline**: with 29107 inputs it is smaller than 60 seconds;
`--plan` prints the exact value for the launch time. A second pass retries
unresolved cases with caps of 300 seconds per instance and 10 per node,
while time remains. Closed, infeasible and invalid cases are not silently
rerun. The campaign lasts at most 22 hours and stops in all cases at
**2026-11-25 15:00 UTC**. This date is specific to the current campaign.
A time limit reports an open result, not optimality; remaining unattempted
inputs are listed explicitly. The second pass need not cover every open
case before the global deadline.

Overrides go after `--background`, for example:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-instances-rabax-overnight --background \
  --jobs 16 --seconds 60 --node-seconds 5 \
  --refine-seconds 300 --refine-node-seconds 10 \
  --max-hours 22 --deadline 2026-11-25T15:00:00Z
```

The sixteen-worker choice was assessed with an early, short pilot on 64
standard instances: 11.06 / 8.55 / 7.71 / 7.85 seconds for 4 / 8 / 16 / 32
processes, with identical 56 closures and 752 evaluated nodes. This pilot
is not a runtime forecast for the exported PPH dataset. It is archived in
`log/parallel-pilot/comparison.csv`. The measured machine exposed 192
physical cores / 384 logical CPUs and no CPU quota on this session.
Existing campaigns keep their recorded settings; defaults affect new runs.

Each invocation creates a fresh timestamp/random-suffix directory under
`tests/SingleFlowDCRBlock/log/overnight-subsolver-rabax/`. It copies the
executable and its three SMS++ shared libraries into a private runtime,
checks their actual load paths and records hashes. A later rebuild does
not change the running experiment. Inputs are read directly from NetCDF
without conversion, and their SHA-256 is checked before and after each
attempt. C, XCost and model constraints are preserved.

For example, the case
`quick/subsolver_comparison/janos-us_8/event1/PPH_benders/iter1_call51/`
contains:

- `BSPar.txt`, `BXCfg.txt`, `InnerBSCfg.txt`: materialized configurations;
- `tree.csv`: B&B tree log;
- `relaxation.log`: SFDCRBRelaxationSolver log and node profiles;
- `stdout.log`, `stderr.log`, `command.json`, `result.json`.

Templates are in `overnight/*.txt.in`. Relative log/configuration names
resolve in that attempt's private working directory. The second pass
uses `refine/...`, and another batch gets a different run directory.
No per-instance log or configuration is reused or overwritten. Starting
the command again creates a new campaign, not a resume into old files.

At the run root:

- `summary.json` records progress and the final stop reason;
- `results.csv` / `results.jsonl` append every completed attempt;
- `best.csv` retains the best actual checked attempt per input;
- `not_run.csv` lists any inputs not attempted before stopping;
- `inputs.json`, `metadata.json`, source snapshots and `runtime/` provide provenance;
- `progress.log` records progress independently of the launcher console.

`results.csv` and `best.csv` include `tree_log_bytes`,
`relaxation_log_bytes`, `node_profiles` and `logging_ok`.
A successful process which evaluated nodes but failed to produce both
nonempty logs is classified as `logging_error`. Logs of killed processes
may be partial or empty and are reported as such. Summaries are refreshed
at most every 15 seconds, and always at completion; append-only result
files and progress remain current between snapshots.

`best.csv` does not manufacture certificates from incomplete partitions
or interrupted process output. A killed process without final JSON has
classification `watchdog_timeout`, `campaign_deadline` or `interrupted`,
without invented LB/UB values. At a cooperative deadline the tree can
contain a final attempted node for which no relaxation compute was started;
then the number of node profiles is smaller than the tree node count.
When free disk space drops below 2 GiB,
dispatch stops and the reason is recorded. Use the printed `kill -TERM PID`
to stop early; active process groups are terminated and the final summary
is written.

A short foreground test on the original numerical case:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-instances-rabax-overnight \
  --pattern 'subsolver_comparison/janos-us_8/event1/PPH_benders/iter1_call51.nc4' \
  --seconds 5 --node-seconds 1 --jobs 1 --quick-only --max-hours 0.05
```

To retry only unresolved or unattempted inputs of an earlier run, pass
`--retry-from RUN_DIRECTORY`. This excludes cases already closed or proved
infeasible. The input hashes must match the original manifest. By default
it reuses the previous frozen executable and its libraries, verifies their
hashes, and copies them into a new runtime; `--exe` explicitly selects an
alternative build. Original results and logs are kept untouched.

For the 30 open inputs of the run started on November 24, a single retry
pass with a five-minute node limit and a one-hour instance limit is:

```bash
bash tests/SingleFlowDCRBlock/batches/batch-instances-rabax-overnight --background \
  --retry-from tests/SingleFlowDCRBlock/log/overnight-subsolver-rabax/20261124T182557Z-1wkkkt0c \
  --jobs 32 --seconds 3600 --node-seconds 300 --watchdog-grace 30 \
  --quick-only --max-hours 2 --deadline none \
  --output-root tests/SingleFlowDCRBlock/log/retry-subsolver-rabax
```

`--deadline none` disables the old absolute calendar deadline; the relative
`--max-hours` cap remains active. With only 30 inputs and 32 workers, the
plan assigns the full 3600-second cap, without automatic shortening.
Replace `--background` with `--plan` to inspect this before launch.
The new run saves `previous-best.csv` and `previous-metadata.json` for
comparison. In the original final pass all 30 stopped at 60 seconds inside
one node, so increasing only the instance limit would not address that stop.

This campaign is deliberately excluded from automatic CTest batteries.
The legacy replay command `input.nc4 inner-config seconds` remains
supported. The `--config input.nc4 BSPar.txt` mode reads root-level PPH
exports as well as standard `Block_0` groups, without modifying the input.

## Authors

- **Antonio Frangioni**  
  Dipartimento di Informatica  
  Università di Pisa

- **Donato Meoli**  
  Dipartimento di Informatica  
  Università di Pisa

## License

This code is provided free of charge under the [GNU Lesser General Public
License version 3.0](https://opensource.org/licenses/lgpl-3.0.html) -
see the [LICENSE](LICENSE) file for details.


## MFDCR with nested RaBAX oracles

`multiflow-rabax/BSPar.txt` configures this chain on the existing multi-flow
instances under `SingleFlowDCRBlock/data/nc4/multi`:

```
BranchAndXSolver (serial DFS, MFDCR)
  LagrangianDualRelaxationSolver
    ParallelBundleSolver (deterministic batch, four workers by default)
      BranchAndXSolver (serial DFS, one per flow)
        SFDCRBRelaxationSolver (adaptive reoptimization, stall 4)
```

The outer branching constraints are dualized in the LDRS master
(`intApplyStrategy=0`); the single-flow oracle keeps its two arc-closure
branching. `int_LDSlv_iBCopy=0` keeps original variable identities for the outer
branching. `intPenConstrBins=1` includes routing binaries even when their
original direct objective coefficient is zero. The proximal penalty is zero,
so the SFDCR oracle retains a linear objective. `strRecoveryBSC` is
`RecoveryBSC.txt`, whose only Solver is DCRPolishSolver: an integral
convexified point whose rates miss the strict check (a rate of 1e-4 left on
an arc out of the path by a linearization weighted next to nothing) is
repaired on its own paths, with no optimization, instead of being discarded;
no Gurobi recovery is run. `Polish.txt` gives it `dblMaxTime=0.1`, since
that is the time LDRS keeps aside for its final recovery (half of the node
time if the recovery Solver had no limit). `intNoRecoveryIfFeasible=1` retains admissible points found by the
Lagrangian iterations. `dblFAccSol=1e-8` belongs to LDRS itself:
physical flow constraints and relaxed coupling rows must both pass before
an incumbent is saved. The resolved MFDCR feasibility tolerance is forwarded
to the commodity checks.

Accuracy is configured by level: outer RaBAX relative tolerance 1e-6,
Bundle relative tolerance 1e-10 with residual tolerance 1e-12, inner RaBAX
1e-8, and SFDCR 1e-10. The oracle objective gap is separate from the
independent physical feasibility check. The former 1e-9 oracle gap could
trigger extensive branching when the affine certificate's arithmetic reserve
left a gap just above that threshold. Using 1e-8 closed all 70 multi-flow
Waxman inputs within the existing ten-second quick node budget, including the
20 formerly open ones, without loosening physical feasibility.
The Bundle LP master reuses the existing
`MPBCfg.txt` (one-thread Gurobi dual simplex with tight feasibility/optimality
tolerances). Gurobi is used only for the Bundle master. It never replaces a
RaBAX/SFDCR flow oracle or solves an auxiliary MFDCR recovery problem.
`dbltStar=1e4` tightens the residual-based Bundle stopping test; it lets the
integral reconstructions of Gblnet_3 and Pern_2 reach the required objective
gap and shared-capacity feasibility. Each flow also exposes its implied
`0 <= r <= U` bounds explicitly. LDRS uses their finite box objective bound
to recognize an infeasible primal when the dual exceeds it. This is a
conditional infeasibility certificate, not a feasible incumbent. Bound changes
are propagated for scalar, batched and abstract capacity edits.
The December 8, 2026 validation on all 1535 inputs finished with 1359 certified
optima, 176 reported infeasible and no open instances, errors or warnings.
The former 35 open cases became 33 certified infeasibilities and the optima
of Gblnet_3 and Pern_2. The archive is
`log/multiflow-rabax/20261208T162319Z-6jb5t48c/`; `validation/audit.json`
cross-checks input hashes, previous feasible bounds, primal admissibility,
the 33 infeasibility proofs and the presence of all attempt logs.
The routing coordinates in `DCRSolution` are combined with the same linear
weights as the rates: fractional routing is preserved for outer branching.
Objective coefficient updates identify the rate variables explicitly; their
positions in a mixed routing/rate objective are not used as arc indices.
This also supports reordered objectives and prevents out-of-range writes
when LDRS adds routing terms. The unit tests cover both directions of this
mapping, mixed coefficient ranges/subsets, and invalid physical arc indices.
Physical validation still applies before an incumbent is accepted; a remaining
gap stays open.

Build in Release mode and launch from the project root (eight instances times
four Bundle workers, both trees sequential):

```bash
bash tests/SingleFlowDCRBlock/batches-multiflow/batch-rabax build
bash tests/SingleFlowDCRBlock/batches-multiflow/batch-rabax --background --jobs 8 --bundle-threads 4
```

`--plan` reports the selected set without solving it. All 1535 currently
available multi-flow inputs are selected by default; `--pattern` and `--limit`
restrict it for a pilot. `--jobs` parallelizes instances and `--bundle-threads`
parallelizes flows inside each instance. Both RaBAX trees stay sequential.
The defaults give every input a 60-second outer quick budget, then a fresh
300-second outer attempt for valid open results after the complete quick pass.
The quick LDRS node cap is 10 seconds and the refine cap is 50 seconds.
These budgets suffice for all multi-flow Waxman inputs with the calibrated
1e-8 flow oracle gap; increasing the cap alone did not resolve the tight-gap
stall in the former configuration. Time is shared across Bundle iterations
and parallel flows, not assigned afresh to every flow. The outer tree still
bounds every node by its remaining time.
`--seconds` and `--refine-seconds` set the common outer budgets.
`--node-seconds` sets the quick node cap; its refine cap
scales by the outer refine/quick ratio unless `--refine-node-seconds` is given.
Exact inner flow oracles receive the remaining enclosing budget; in-flight
work can delay its return slightly.

`--flow-accuracy E` overrides `dblAbsAcc` and `dblRelAcc` in the frozen
`FlowBX.txt`. It changes the inner objective gap only; the SFDCR rate solve,
Bundle accuracy and physical feasibility checks retain their configured
tolerances. This allows objective precision and time budgets to be calibrated
independently using the same quick/refine procedure.

Each launch starts the unique-instance count at zero, freezes the executable,
shared libraries, the Gurobi backend plugin and BSCs, and stores its archive
under `log/multiflow-rabax/<timestamp>/`. Each input/attempt has stdout/stderr,
`outer-tree.csv`, machine-readable `solve-result.json`, configurations and the
command. Inner parallel flows do not append to a shared relaxation logfile.
`metadata.json` records that the only primal recovery is DCRPolishSolver
and Gurobi is the master only. The runner rejects configurations with any
other recovery, and freezes the BSCs and native Gurobi library with the runtime.
Quick/refine times are accumulated while attempt records are preserved.
`summary.json` separates `tester_passed` (valid answers, possibly open),
`closed`, `reported_infeasible`, and `errors`. `tester_failed` preserves all
raw nonzero tester exits: the shared single-solver checker also returns a
nonzero exit when no primal exists because the model is reported infeasible.
Such reports are kept separate from numerical/physical validation failures,
and are not counted as independently validated closed optima.
`instances_with_warnings` counts instances with warning messages in either
attempt; warnings are retained independently of the validation verdict.
The tester checks both mutual capacity rows and physical single-flow
feasibility with relative tolerance 1e-8. An open gap is never labeled closed
merely because the tester accepts it. SIGTERM stops dispatch and active process
groups. The launcher prints its PID and console path and returns immediately.
The launcher rejects binaries older than the primal-validation sources;
`--exe` can select an independently built, validated executable.

## MFDCR comparison and Bundle worker scaling

`batches-multiflow/batch-compare` reuses the same runner, input selection and
nightly-style quick/refine procedure for three configurations:

| Variant | Complete model | Flow oracle | Bundle workers |
| --- | --- | --- | --- |
| `gurobi-direct` | Gurobi | — | — |
| `gurobi-oracles` | sequential RaBAX → PPH/LDRS → Bundle | Gurobi | 1, 2, 4, 8 |
| `sfdcr` | sequential RaBAX → PPH/LDRS → Bundle | sequential RaBAX → SFDCR | 1, 2, 4, 8 |

Every oracle uses one thread. The Bundle LP master also uses one thread.
Only independent flow evaluations run concurrently within an instance; with
fewer commodities than workers some workers necessarily remain idle.
The two PPH variants share budgets, stopping tolerances, physical checks,
disabled auxiliary recovery and all other settings. Direct Gurobi has no
time limit and runs after the Bundle passes. It uses the same outer objective
tolerance (1e-6); both kinds of flow oracle request 1e-8 objective accuracy.

```bash
bash tests/SingleFlowDCRBlock/batches-multiflow/batch-compare build
bash tests/SingleFlowDCRBlock/batches-multiflow/batch-compare --background --jobs 1 --workers 1 2 4 8
```

This selects all multi-flow inputs and performs nine passes. `--jobs 1`
avoids competition between instances when measuring worker speedups.
The build command uses the separate `build-mfdcr-compare` Release directory,
so changing the normal `build` directory to Debug does not affect it.
`--repeats 3` repeats the measurements, alternating the order of the PPH
backends and worker counts. `--jobs 16 --cpu-budget 32` instead measures a
campaign with parallel instances: concurrency is capped at `min(16,32/workers)`.
Such measurements include resource contention and changing concurrency.
`--plan` inspects the schedule; repeatable `--pattern` filters select pilots.
Each campaign restarts the unique-instance counter at zero; repeated variants
are counted separately as measurements.

The Gurobi BSCs are `BSPar-Gurobi.txt`/`DirectGurobi.txt` and
`FlowBSC-Gurobi.txt`/`FlowGurobi.txt` in `multiflow-rabax/`.
They select `ScaledGurobiDCRSolver`, a physical adapter linked into
`MultiFlowDCRBlock_test`, sharing its scaled SOCP builder with `SFDCR_compare`.
It uses original shared capacities for the complete multi-flow model and
retains each flow model across objective and arc-closure updates. Rate and
delay scales are 10000 and 10; the objective divisor starts at 100000 and
increases with Lagrangian costs to bound coefficient magnitudes. Bounds and
absolute tolerances are converted to original units on every call.
For integral routing, the equivalent auxiliary rate `q=r+U(1-x)` avoids
zero-rate unused-arc cone degeneracy. All recovered points are independently
checked against the original physical model, with no rate clipping.

The shared `NativeGurobi.prm` aliases `compare/Gurobi.prm`: Threads=1,
IntegralityFocus=1, IntFeasTol=1e-9, NumericFocus=2, ScaleFlag=2,
FeasibilityTol=OptimalityTol=1e-9 and BarQCPConvTol=1e-10. The adapter also
sets MIQCPMethod=0, PreMIQCPForm=1 and BarHomogeneous=1. Numerical retries
copy the mathematical model into a clean environment and use NumericFocus=3.
A further attempt uses BarQCPConvTol=1e-9 to avoid unstable barrier convergence;
the last tries outer approximation with MIQCPMethod=1, ScaleFlag=0 and
Aggregate=0. All attempts retain the same independent physical and objective
gap acceptance criteria.
Retry time counts against the
same enclosing budget. Effective parameters and the objective divisor are
saved. Numerical/suboptimal native bounds are not accepted as certificates;
an insufficient objective gap remains explicitly unresolved. Parameter
choices do not guarantee that Gurobi will avoid every numerical failure.

Native Gurobi MIP bounds are now retained only as diagnostics. A separate
verifier builds valid supporting cuts for the rotated cones, relaxes the
linear rows and variable bounds outward for roundoff, and checks LP dual
multipliers using interval arithmetic and the stationarity residual over a
finite variable box. Routing disjunctions strengthen this bound without
trusting numerical node bounds. Cuts and the LP basis survive cost updates;
structural edits invalidate the verification model. On a budget exit every
unresolved verification leaf remains in the reported lower bound. If that
bound does not close the gap, the result stays open even when native Gurobi
reported optimal. This avoids promoting a numerically biased primal value
to a lower-bound certificate after cancellation of large Lagrangian terms.

`FlowGurobi.txt` sets `dblCertificateMaxTime=1` second and
`intCertificateMaxNodes=128` per evaluation, within the remaining enclosing
node budget. `DirectGurobi.txt` sets both to zero (unlimited), so direct
Gurobi and its verification have no separate time or node cap. Numerical
stopping can still leave an unresolved interval. Oracle logs retain both
`native_lower` and `checked_lower`, and `certificate_seconds`; verification
time is included in solver compute time.

All three variants additionally receive the same strict primal validation
(DCRPrimal.h of the module, the same code as DCRPolishSolver).
It uses outward-rounded physical checks and can polish the saved rates on
the SAME integer paths: remove tolerated capacity excess, then compensate
delay using spare capacity on other selected arcs. This invokes no additional
solver. Only a strictly verified point supplies the comparison's UB and
closed status. `native_ub`, `primal_polished` and `validation_seconds` retain
the original value and validation overhead; `solution.csv` is the raw point
and `strict-solution.csv` is the validated point. Failed polishing leaves the
run open and never substitutes an unverified cost. Input capacities and all
solver feasibility tolerances remain unchanged.

The focused regression checks the formerly accepted capacity excess of
`topo/Garr201108_2`, strict fixed-path repair, and checked lower bounds with
large cost multipliers, cost changes and arc closure/reopening:

```bash
cmake --build build-mfdcr-compare --target MultiFlowDCR_numerical_validation_test
ctest --test-dir build-mfdcr-compare -R MultiFlowDCR_numerical_validation_test --output-on-failure
```

Archives go to `log/multiflow-comparison/<timestamp>/`. At the root,
`comparison.csv`/`.json` contain each instance/backend/worker measurement,
total solve time, wall time, Bundle iterations, evaluations and evaluation
wall time. `summary.json` reports unique inputs, valid paired speedups and
bound conflicts. Evaluation time is elapsed time spent evaluating functions,
not the sum of CPU times of parallel oracles. Speedups exclude open results,
invalid primals, warnings, failures and incompatible bounds. Each reported
speedup uses a valid one-worker result from the same backend and repetition;
the Gurobi ratio uses the matching direct result. The number of valid pairs
is reported because solved cohorts may differ across worker counts.
The CSV also includes evaluations per second, wall seconds per evaluation
and evaluation counts relative to the serial run. These raw workload metrics
remain available for open runs; they do not represent speedups to optimality.
Cross-solver bound comparisons use the same 1e-6 relative objective tolerance
as the outer solve. Positive LB-minus-UB differences exceeding the stricter
1e-8 diagnostic threshold but below the requested objective tolerance are
retained as `small_bound_discrepancies`; they are still numerical discrepancies,
and the report does not silently replace either bound.

Every pass/instance/attempt retains `stdout.log`, `stderr.log`,
`solve-result.json`, configurations and commands. PPH variants add `pph.log`
with PPH and `BUNDLESTAT` timing records; Gurobi adds private
`gurobi-model-<id>.log`, effective `.prm` and `-calls.jsonl` files per oracle.
`outer-tree.csv` belongs to the RaBAX variants. Errors are retained while
remaining measurements continue; incompatible bounds, changed inputs/runtime
or a setup failure stop the campaign. `completion.json` distinguishes a
completed campaign from one with failed passes. The launcher prints the PID
and console path; `kill -TERM <PID>` stops the runner and active children.

The first pass checks that the current build is up to date and freezes its
runtime, unmodified base configurations and runner sources. Subsequent passes
reuse that hash-verified snapshot, including the runner itself, even if the
workspace is edited or rebuilt during the campaign. A setup failure stops
dispatch immediately instead of creating empty later passes.

For live counters (including the current quick/refine phase), run from the
project root, replacing RUN_DIRECTORY with the path printed by the launcher:

```bash
watch -n 5 python3 tests/SingleFlowDCRBlock/show_multiflow_progress.py RUN_DIRECTORY
```

The monitor distinguishes pending, running, finished and failed passes and
prints optima, open cases, reported infeasibilities, errors and warnings.

For a combined RaBAX-only campaign, use
`bash tests/SingleFlowDCRBlock/batches/batch-rabax-only --jobs 32 --bundle-workers 1 2 4`.
It creates a single `log/rabax-only/<timestamp>/` archive. SFDCR runs DFS and
BestFirst on all exported inputs with 32 concurrent instance slots. In
parallel, MFDCR runs the RaBAX/SFDCR oracle with 1, 2 and 4 Bundle workers,
sequential passes with respectively 32, 16 and 8 concurrent instances.
Each group therefore has its own nominal 32-thread budget. Direct Gurobi
and Gurobi flow-oracle comparison runs are excluded; the MFDCR Bundle LP
master still uses its configured solver. The same physical configurations,
quick/refine ordering, frozen runtime and per-input logging are reused.

The archive contains `SFDCR`, `MFDCR-w1`, `MFDCR-w2`, `MFDCR-w4`, the frozen
`MFDCR-prepared` runtime, `console.log`, `pid` and live `status.json`.
`show_multiflow_progress.py` also accepts this combined archive. At completion
`audit.json` checks exit codes, completeness, input integrity, logging and
bound compatibility across the MFDCR worker counts. Open intervals are
reported separately from errors; `checks_passed` records the final verdict.
`tail -f` on the launcher's `console.log` shows pass transitions; the per-pass
`progress.log` shows individual completed instances. Counts refer to unique
inputs within a pass, so a refine attempt does not increase the input count.
