"""Result-contract regressions; no solver license is needed."""
import importlib.util
from pathlib import Path
import unittest
import tempfile

spec = importlib.util.spec_from_file_location('comparison', Path(__file__).resolve().parents[1] / 'run_comparison.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


def result(lb, ub, closed=True):
    return dict(routing_model='single_simple_path', lb=lb, ub=ub, cost=ub, feasible=True, rounded_feasible=True,
                consistent=True, closed=closed, seconds=2)


class ComparisonTest(unittest.TestCase):
    def test_spt_and_confirmation_configuration(self):
        cfg = (Path(__file__).parent / 'InnerBSCfg.txt').read_text()
        for name, value, allowed in [('intSPTSearch', 0, (0, 1)), ('intDualConfirmations', 2, None), ('intRefineStall', 4, None)]:
            edited, selected = module.reoptimization_configuration(cfg, value, name, allowed)
            self.assertEqual(value, selected)
            self.assertIn(name + ' ' + str(value) + '\n', edited)
            with self.assertRaises(ValueError):
                module.reoptimization_configuration(cfg, -1, name, allowed)

    def test_reoptimization_configuration(self):
        cfg = (Path(__file__).parent / 'InnerBSCfg.txt').read_text()
        for mode in (0, 1, 2):
            edited, selected = module.reoptimization_configuration(cfg, mode)
            self.assertEqual(selected, mode)
            self.assertIn('intReoptStrategy ' + str(mode) + '\n', edited)
            self.assertEqual(edited.replace('intReoptStrategy ' + str(mode), 'intReoptStrategy 2'), cfg)
        for invalid in (-1, 3):
            with self.assertRaises(ValueError):
                module.reoptimization_configuration(cfg, invalid)
        with self.assertRaises(ValueError):
            module.reoptimization_configuration('')

    def test_gurobi_parameter_overlay_changes_only_requested_parameters(self):
        base = (Path(__file__).parent / 'Gurobi.prm').read_text()
        retry = (Path(__file__).parent / 'Gurobi-retry-1.prm').read_text()
        text = module.parameter_overlay(base, retry)
        self.assertIn('BarQCPConvTol 1e-10\n', base)
        self.assertIn('BarQCPConvTol 1e-11\n', text)
        self.assertEqual(sum(l.startswith('BarQCPConvTol ') for l in text.splitlines()), 1)
        self.assertIn('Threads 1\n', text)
        self.assertIn('IntegralityFocus 1\n', text)
        with self.assertRaises(ValueError):
            module.parameter_overlay(base, 'Threads 1\nThreads 4\n')

    def test_numerical_retries_and_witness_trigger_apply_to_every_instance(self):
        peer = result(9.999999, 10)
        good = dict(result(10, 10), native_status=2, input_unchanged=True, logging_ok=True)
        self.assertFalse(module.gurobi_needs_retry(good, [peer]))
        bad = dict(good, native_status=12, consistent=False, closed=False)
        self.assertTrue(module.gurobi_needs_retry(bad, [peer]))
        incompatible = dict(good, lb=11, ub=12, cost=12)
        self.assertTrue(module.gurobi_needs_retry(incompatible, [peer]))
        for patch in (dict(interrupted=True), dict(input_unchanged=False),
                      dict(logging_ok=False), dict(configuration_error='wrong threads')):
            self.assertFalse(module.gurobi_needs_retry(dict(bad, **patch), [peer]))
        infeasible = dict(good, status=5, closed=False, feasible=False, rounded_feasible=False)
        self.assertFalse(module.gurobi_needs_retry(infeasible, []))
        self.assertTrue(module.gurobi_needs_retry(infeasible, [peer]))

    def test_failed_retry_cannot_reselect_an_incompatible_closed_bound(self):
        peer = result(9.999999, 10)
        bad_bound = dict(result(11, 12), solver='gurobi', native_status=2,
                         seconds=1, logging_ok=True)
        failed = dict(result(0, 20, False), solver='gurobi', native_status=12,
                      consistent=False, bound_certified=False, seconds=2, logging_ok=True)
        merged = module.aggregate_gurobi_attempts([bad_bound, failed], [peer])
        self.assertFalse(merged['closed'])
        self.assertEqual(merged['native_status'], 12)
        self.assertEqual(merged['seconds'], 3)

    def test_successful_retry_keeps_all_time_warnings_and_logs(self):
        peer = result(9.999999, 10)
        failed = dict(result(0, 20, False), solver='gurobi', native_status=12,
                      consistent=False, bound_certified=False, seconds=2, logging_ok=True,
                      log_file='gurobi/solver.log', numerical_warnings=['Numeric error'])
        recovered = dict(result(9.999999, 10), solver='gurobi', native_status=2,
                         seconds=3, logging_ok=True, log_file='gurobi-retry-1/solver.log')
        merged = module.aggregate_gurobi_attempts([failed, recovered], [peer])
        self.assertTrue(merged['closed'])
        self.assertEqual(merged['seconds'], 5)
        self.assertEqual(merged['numerical_warnings'], ['Numeric error'])
        self.assertEqual(merged['attempts'], 2)
        self.assertEqual(len(merged['attempt_logs']), 2)

    def test_numeric_and_suboptimal_raw_bounds_are_not_certificates(self):
        for status in (4, 12, 13):
            grb = dict(result(20, 21, False), solver='gurobi',
                       native_status=status, consistent=False)
            row = module.compare(result(9.999999, 10), grb)
            self.assertFalse(row['bound_conflict'])
            self.assertTrue(row['uncertified_bound_conflict'])
            self.assertFalse(row['both_closed'])
            self.assertIsNone(row['speedup_gurobi_over_sfdcr'])

    def test_uncertified_flag_is_respected_even_if_closed_is_wrong(self):
        grb = dict(result(20, 20), bound_certified=False)
        row = module.compare_three(result(10, 10), result(10, 10), grb)
        self.assertFalse(row['bound_conflict'])
        self.assertTrue(row['uncertified_bound_conflict'])
        self.assertFalse(row['all_closed'])

    def test_trusted_bound_is_checked_against_an_uncertified_run_incumbent(self):
        grb = dict(result(5, 6, False), solver='gurobi', native_status=13,
                   bound_certified=False)
        row = module.compare(result(10, 11), grb)
        self.assertTrue(row['bound_conflict'])

    def test_unlabelled_historical_results_are_not_assumed_to_be_paths(self):
        legacy = result(10, 10)
        del legacy['routing_model']
        row = module.compare(result(10, 10), legacy)
        self.assertFalse(row['routing_model_match'])
        self.assertFalse(row['both_closed'])

    def test_different_routing_models_are_not_compared(self):
        path = dict(result(10, 10), routing_model='single_simple_path')
        circulation = dict(result(-17, -17), routing_model='binary_flow')
        row = module.compare(path, circulation)
        self.assertFalse(row['routing_model_match'])
        self.assertFalse(row['both_closed'])
        self.assertFalse(row['bound_conflict'])
        self.assertIsNone(row['speedup_gurobi_over_sfdcr'])

    def test_refine_only_valid_unresolved_results(self):
        row = dict(status=11, consistent=True, logging_ok=True,
                   input_unchanged=True, closed=False)
        self.assertTrue(module.needs_refinement(row))
        for status in (10, 12, 20):
            self.assertTrue(module.needs_refinement(dict(row, status=status)))
        for patch in (dict(closed=True), dict(status=5), dict(status=0),
                      dict(consistent=False), dict(logging_ok=False),
                      dict(input_unchanged=False), dict(interrupted=True)):
            self.assertFalse(module.needs_refinement(dict(row, **patch)))

    def test_cut_budget_configuration_and_zero(self):
        template = (Path(__file__).parent / 'InnerBSCfg.txt').read_text()
        text, values = module.cut_configuration(template, 2, 0)
        self.assertIn('intInitialCuts 2\n', text)
        self.assertIn('intMaxCuts 0\n', text)
        self.assertEqual(values, dict(intInitialCuts=2, intMaxCuts=0))
        self.assertIn('intInitialCuts 8\n', template)
        self.assertEqual(module.cut_configuration(text)[1], values)
        with self.assertRaises(ValueError):
            module.cut_configuration(template, -1, 32)
        with self.assertRaises(ValueError):
            module.cut_configuration(template + 'intMaxCuts 8\n')

    def test_false_gurobi_bound_near_zero(self):
        row = module.compare(result(-4.0811923, -4.0811907), result(-4.07, -4.07))
        self.assertTrue(row['bound_conflict'])
        self.assertFalse(row['both_closed'])
        self.assertIsNone(row['speedup_gurobi_over_sfdcr'])

    def test_feasible_witness_falsifies_bound_even_with_open_gap(self):
        row = module.compare(result(0, 9, False), result(10, 10))
        self.assertTrue(row['bound_conflict'])

    def test_overlapping_closed_intervals(self):
        row = module.compare(result(9.999999, 10), result(9.999998, 10.000001))
        self.assertTrue(row['both_closed'])
        self.assertEqual(row['speedup_gurobi_over_sfdcr'], 1)

    def test_rounding_failure_is_not_a_closed_comparison(self):
        grb = result(10, 10)
        grb['rounded_feasible'] = False
        self.assertFalse(module.compare(result(10, 10), grb)['both_closed'])

    def test_false_infeasibility_detected_by_witness(self):
        row = module.compare(result(9, 10), dict(routing_model='single_simple_path', status=5, consistent=True, lb='inf', ub='inf'))
        self.assertTrue(row['bound_conflict'])

    def test_partial_result_has_no_speedup(self):
        row = module.compare(result(1, 10, False), result(10, 10))
        self.assertFalse(row['both_closed'])
        self.assertIsNone(row['speedup_gurobi_over_sfdcr'])

    def test_three_way_check_detects_strategy_conflict(self):
        row = module.compare_three(result(1, 2), result(3, 4), result(0, 5))
        self.assertTrue(row['bound_conflict'])
        self.assertFalse(row['all_closed'])
        self.assertIsNone(row['speedup_gurobi_over_dfs'])
        self.assertIsNone(row['speedup_gurobi_over_bestfirst'])
        self.assertFalse(row['comparisons']['dfs_vs_gurobi']['bound_conflict'])
        self.assertFalse(row['comparisons']['bestfirst_vs_gurobi']['bound_conflict'])

    def test_each_strategy_accumulates_its_own_attempts(self):
        quick = dict(result(1, 10, False), seconds=1, logging_ok=True, log_file='dfs-quick/solver.log')
        refine = dict(result(9.999999, 10), seconds=3, logging_ok=True, log_file='dfs-refine/solver.log')
        dfs = module.aggregate_attempts([quick, refine])
        bestfirst = module.aggregate_attempts([dict(result(9.999999, 10), seconds=2, logging_ok=True)])
        self.assertEqual(dfs['seconds'], 4)
        self.assertEqual(dfs['attempts'], 2)
        self.assertEqual(bestfirst['seconds'], 2)
        row = module.compare_three(dfs, bestfirst, dict(result(9.999999, 10), seconds=8))
        self.assertTrue(row['all_closed'])
        self.assertEqual(row['speedup_gurobi_over_dfs'], 2)
        self.assertEqual(row['speedup_gurobi_over_bestfirst'], 4)

    def test_missing_node_log_is_detected(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            for name in ('sfdcr.log', 'tree.csv', 'stdout.log'):
                (folder / name).write_text('output\n')
            (folder / 'stderr.log').touch()
            (folder / 'solver.log').symlink_to('sfdcr.log')
            self.assertFalse(module.audit_logs(folder, 'sfdcr', 1)['logging_ok'])
            (folder / 'relaxation.log').write_text('[node_profile]\n')
            self.assertTrue(module.audit_logs(folder, 'sfdcr', 1)['logging_ok'])

    def test_gurobi_log_and_empty_stderr_are_valid(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            for name in ('gurobi.log', 'stdout.log'):
                (folder / name).write_text('output\n')
            (folder / 'stderr.log').touch()
            (folder / 'solver.log').symlink_to('gurobi.log')
            self.assertTrue(module.audit_logs(folder, 'gurobi', 1)['logging_ok'])


if __name__ == '__main__':
    unittest.main()
