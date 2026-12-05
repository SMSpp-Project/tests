# -*- coding: utf-8 -*-
"""
Generator of the scenario trees of the cases of Man0euVRE.

The workflow cases-man0euvre of SPSUnipi/RESILIENT-instances writes each case
as a flat stochastic network, `resilient_<case>.nc`, whose scenarios are
named `<climate year>_<draw>`, and solves it with PyPSA + HiGHS into
`resilient_<case>_highs.nc`. Here the same network is written as a
MultiStageStochasticBlock whose outer realizations group its scenarios: by
climate year where a year has more than one draw (d12_s52, d12_s105), by
OUTER consecutive years where it has one (d12_s21). The only here-and-now
Variable being the design, the tree has the same extensive form as the flat
network, hence the objective of the solved network, the objective constant
included, is the reference of both forms written: the design in the UCBlock
of each scenario, `man0euvre_<case>_o<k>_mssb.nc`, which
`MultiStageStochasticBlock/batches/batch-man0euvre` runs, and the design in
an InvestmentBlock over the tree (investment_outside),
`man0euvre_<case>_o<k>_mssb_ib.nc`, which
`InvestmentBlock/batches/batch-man0euvre` runs. The options are those of the
workflow (config.yaml): the intermittent carriers, the demand and the
availability of the renewables in the scenarios.

Usage:
    python man0euvre_tree_generator.py <networks directory> <output directory>
                                       [case ...]

with no case, every case of CASES is written.
"""

import sys
from collections import OrderedDict
from pathlib import Path

import pypsa

from pypsa2smspp.transformation import Transformation

# the intermittent carriers of cases-man0euvre/config.yaml
INTERMITTENT = ["solar", "solar-hsat", "onwind", "offwind-ac", "offwind-dc",
                "offwind-float", "PV", "wind", "ror", "hydro"]

PARAMETERS = ["demand", "renewable_maxpower"]

# the cases, and the consecutive years an outer realization groups where a
# year has one draw
CASES = ["d12_s21", "d12_s52", "d12_s105"]
OUTER = 7


def groups_of(network):
    """The outer realizations of the tree, with their probabilities."""
    weight = network.scenario_weightings["weight"]
    years = OrderedDict()
    for s in weight.index:
        years.setdefault(s.split("_")[0], []).append(s)
    if all(len(v) == 1 for v in years.values()):
        flat = [v[0] for v in years.values()]
        parts = [flat[k:k + OUTER] for k in range(0, len(flat), OUTER)]
    else:
        parts = list(years.values())
    groups = {}
    for g, part in enumerate(parts):
        p = float(weight[part].sum())
        groups[f"o{g}"] = {"probability": p,
                           "scenarios": {s: float(weight[s]) / p
                                         for s in part}}
    return groups


def write(network, groups, out, form, investment):
    """Writes the tree in the form asked, returning its file."""
    t = Transformation(
        name=form,
        capacity_expansion_ucblock=not investment,
        intermittent_carriers=INTERMITTENT,
        workdir=str(out / "work"),
        stochastic_parameters={"stochastic_type": "mssb",
                               "parameters": PARAMETERS,
                               "tree": {"groups": groups},
                               "investment_outside": investment},
        overwrite=True,
    )
    t.create_model(network.copy(), verbose=False)
    target = out / f"{form}.nc"
    t.sms_network.to_netcdf(str(target), force=True)
    return target


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 1
    nets = Path(argv[1]).resolve()
    out = Path(argv[2]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    cases = argv[3:] or CASES
    refs = {"mssb": [], "ib": []}
    for case in cases:
        n = pypsa.Network(str(nets / f"resilient_{case}.nc"))
        solved = pypsa.Network(str(nets / f"resilient_{case}_highs.nc"))
        value = float(solved.objective) + float(
            getattr(solved, "objective_constant", 0.0) or 0.0)
        groups = groups_of(n)
        tag = f"man0euvre_{case}_o{len(groups)}_mssb"
        for form, investment in ((tag, False), (f"{tag}_ib", True)):
            written = write(n, groups, out, form, investment)
            print(f"{written.name}: {len(groups)} outer realizations, "
                  f"{len(n.scenarios)} scenarios", flush=True)
            refs["ib" if investment else "mssb"].append(
                f"REF_OBJ[{form}.nc]={value:.13e}")
    print("\n# MultiStageStochasticBlock/batches/batch-man0euvre")
    print("\n".join(refs["mssb"]))
    print("\n# InvestmentBlock/batches/batch-man0euvre")
    print("\n".join(refs["ib"]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
