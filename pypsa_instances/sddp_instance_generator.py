# -*- coding: utf-8 -*-
"""
Generator of the SDDPBlock instances of the PyPSA-Eur network.

An SDDPBlock has no first-stage design, hence each network is first solved
by PyPSA as the two-stage problem it is, and its capacities are fixed at that
optimum, with the capital costs zeroed; the scenarios are made equally
likely, since SDDPSolver takes them so [see
SDDPBlock::prepare_generator_pool()]. On this operational network the
scenarios decouple, and the reference is the mean of the optimum of each of
them, by PyPSA + HiGHS. The network is then written by pypsa2smspp as an
SDDPBlock, once with one stage, which must give the reference, and once with
stages of STAGE snapshots, whose policy cannot do better than the reference.

The networks are the flat ones of the trees of `tree_instance_generator.py`
(the references of pypsa2smspp write them under `test/output/mssb_tree`), the
hydro units being the state passed from a stage to the next. Each SDDPBlock is
written in a directory of its own, `<name>_sddp<T>`, holding `SDDPBlock.nc4`,
the UCBlocks of its stages `Block_<t>.nc4` and `zero_cuts.nc4`, one null cut
per stage, on which a simulation is the operational problem of its scenario.

Usage:
    python sddp_instance_generator.py <output directory> [tree ...]

with no tree, every tree of TREES is written.
"""

import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from _pypsa2smspp import TEST  # noqa: E402, the test networks of pypsa2smspp

import netCDF4
import pypsa

from pypsa2smspp.transformation import Transformation

DATA = TEST / "output" / "mssb_tree"   # written by the references of pypsa2smspp

SOLVER_OPTIONS = {"threads": 1, "solver": "simplex",
                  "primal_feasibility_tolerance": 1e-9,
                  "dual_feasibility_tolerance": 1e-9}

# the snapshots of a stage of the multi-stage SDDPBlock
STAGE = 6

# name of the tree -> the parameters its scenarios change
TREES = {
    "network_small_fewsectors__snap24__c3_d3_both":
        ["demand", "renewable_maxpower", "hydro_inflow"],
    "network_small_fewsectors__snap24__c3_d3_hydro":
        ["demand", "hydro_inflow"],
}

NOMINAL = (("generators", "p_nom"), ("links", "p_nom"), ("stores", "e_nom"),
           ("storage_units", "p_nom"), ("lines", "s_nom"))


def operational(network):
    """The network at the capacities of its two-stage optimum."""
    solved = network.copy()
    solved.optimize(solver_name="highs", solver_options=SOLVER_OPTIONS)
    n = network.copy()
    for component, nominal in NOMINAL:
        static = getattr(n, component)
        if static.empty:
            continue
        optimum = getattr(solved, component)[nominal + "_opt"]
        static.loc[optimum.index, nominal] = optimum.values
        static[nominal + "_extendable"] = False
        static["capital_cost"] = 0.0
    # the hydro units as the stages of the SDDPBlock have them: a cyclic one
    # starts from half of its volume and is not cyclic [see _sddp_stage()]
    su = n.storage_units
    hydro = su.carrier.astype(str).str.strip().str.lower().isin(
        {"hydro", "phs"}) & su.cyclic_state_of_charge.astype(bool)
    su.loc[hydro, "state_of_charge_initial"] = (
        0.5 * su.p_nom * su.max_hours)[hydro]
    su.loc[hydro, "cyclic_state_of_charge"] = False
    n.scenario_weightings["weight"] = 1.0 / len(n.scenarios)
    return n


def reference(n):
    """The mean of the optimum of each scenario, the constant included."""
    total = 0.0
    for s in n.scenarios:
        d = n.get_scenario(s)
        d.optimize(solver_name="highs", solver_options=SOLVER_OPTIONS)
        total += float(d.objective) + float(
            getattr(d, "objective_constant", 0.0) or 0.0)
    return total / len(n.scenarios)


def write(n, parameters, out_dir, per_stage):
    """Writes the SDDPBlock of n with stages of per_stage snapshots."""
    if out_dir.exists():
        shutil.rmtree(out_dir)
    t = Transformation(
        name=out_dir.name,
        capacity_expansion_ucblock=False,
        enable_thermal_units=False,
        workdir=str(out_dir),
        stochastic_parameters={"stochastic_type": "sddp",
                               "parameters": parameters,
                               "snapshots_per_stage": per_stage},
        overwrite=True,
    )
    t.create_model(n.copy(), verbose=False)
    t.sms_network.to_netcdf(str(out_dir / "SDDPBlock.nc4"), force=True)

    # one null cut per stage on the volumes of the reservoirs, without which
    # the empty future cost of a stage leaves its problem unbounded
    stages = len(t.sddp_data["stages"])
    size = len(t.sddp_data["initial_state"])
    with netCDF4.Dataset(out_dir / "zero_cuts.nc4", "w") as f:
        f.createDimension("TimeHorizon", stages)
        for s in range(stages):
            g = f.createGroup(f"PolyhedralFunction_{s}")
            g.createDimension("PolyFunction_NumVar", size)
            g.createDimension("PolyFunction_NumRow", 1)
            g.createVariable("PolyFunction_A", "f8", (
                "PolyFunction_NumRow", "PolyFunction_NumVar"))[:] = 0.0
            g.createVariable("PolyFunction_b", "f8",
                             ("PolyFunction_NumRow",))[:] = 0.0

    # the files of the run that the instance does not need
    for f in out_dir.iterdir():
        if f.name != "SDDPBlock.nc4" and f.name != "zero_cuts.nc4" and \
           not ( f.name.startswith("Block_") and f.suffix == ".nc4" ):
            f.unlink() if f.is_file() else shutil.rmtree(f)
    return stages, len(n.scenarios), size


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    out = Path(argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    wanted = set(argv[2:])
    refs = []
    for name, parameters in TREES.items():
        if wanted and ( name not in wanted ):
            continue
        n = operational(pypsa.Network(str(DATA / f"{name}_flat.nc")))
        value = reference(n)
        for per_stage in ( len(n.snapshots), STAGE ):
            stages = len(n.snapshots) // per_stage
            case = f"smspp_{name}_sddp{stages}"
            T, S, X = write(n, parameters, out / case, per_stage)
            print(f"{case}: {T} stages, {S} scenarios, {X} reservoirs",
                  flush=True)
        refs.append(f"REF_OBJ[smspp_{name}]={value:.13e}")

    print("\n# InvestmentBlock/batches-sddp/batch-pypsa")
    print("\n".join(refs))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
