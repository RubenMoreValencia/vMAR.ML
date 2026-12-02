"""F4.2 real-library tests; no mocks or substituted Python mathematics."""

import math
import os
import shutil
import sys
import tempfile
from pathlib import Path
import unittest
from concurrent.futures import ThreadPoolExecutor
from types import SimpleNamespace

from vmar_ml import _native

from vmar_ml import (
    ABIMismatchError, ClosedResourceError, COMPARABLE, EvaluationCase,
    INSUFFICIENT_DATA, LearnedBase, LibraryNotFoundError, NO_COMPARABLE,
    Trace, VmarMLError, classify_regime, compute_metrics, detect_frontier,
    evaluate_offline, get_native, norm2,
)


def frozen(run_id, loss=0.8, **kwargs):
    trace = Trace.create(
        run_id=run_id, variable_id="variable-y", dataset_id="dataset-a",
        source_engine="fixture", source_revision="F4.2", loss_definition="mse",
        parameter_count=2, state_capacity=2, attempt_capacity=1,
        theta_capture="full", **kwargs,
    )
    trace.append_state(k=0, loss=1.0, gradient_norm=0.5,
                       theta=[0.0, 0.0], learning_time=0.0)
    trace.append_attempt(proposal_id=1, base_k=0, attempts=1,
                         rejected=0, accepted=True,
                         requested_step=0.1, effective_step=0.1)
    trace.append_state(k=1, loss=loss, gradient_norm=0.1,
                       theta=[0.3, 0.4], learning_time=0.1)
    trace.seal()
    return trace


def evaluation_case(trace, *, seed=41, budget=2, cohort="cohort-a", policy="fixed"):
    return EvaluationCase(trace=trace, architecture_id="mlp-2", cohort_id=cohort,
                          split_id="test", dynamics_mode="local", integrator_id="fixed",
                          policy_id=policy, metric_source_id="observed-loss",
                          seed=seed, attempt_budget=budget)


class NativeBindings(unittest.TestCase):
    def setUp(self):
        self.library = os.environ.get("VMAR_ML_LIBRARY_PATH")
        if not self.library:
            self.fail("VMAR_ML_LIBRARY_PATH is required; F4.2 tests never skip the native ABI")

    def test_01_abi_and_binary_loading(self):
        native = get_native(self.library)
        self.assertEqual(native.lib.vmar_ml_ffi_abi_version(), 65536)
        self.assertEqual(native.lib.vmar_ml_ffi_features(), 31)
        with self.assertRaises(LibraryNotFoundError):
            get_native("/nonexistent/vmar-ml-ffi-forbidden.so")
        wrong = object.__new__(_native.Native)
        wrong.lib = SimpleNamespace(
            vmar_ml_ffi_abi_version=lambda: 65537,
            vmar_ml_ffi_kernel_api_version=lambda: 65536,
            vmar_ml_ffi_pointer_width=lambda: 8,
        )
        with self.assertRaises(ABIMismatchError):
            wrong._check_abi()

    def test_02_m01_m02_copies_ownership_and_missingness(self):
        with frozen("Rubén-01") as trace:
            self.assertEqual(trace.counts(), (2, 1, 2))
            self.assertTrue(trace.sealed)
            self.assertEqual(trace.metadata("run_id"), "Rubén-01")
            self.assertIsNone(trace.metadata("not_found"))
            snapshot = trace.state(1)
            attempt = trace.attempt(0)
            metrics = compute_metrics(trace, 1)
            self.assertTrue(attempt.accepted)
            self.assertAlmostEqual(snapshot.loss, .8)
            self.assertEqual(snapshot.theta, (.3, .4))
            self.assertAlmostEqual(metrics.delta_loss, -.2)
            self.assertAlmostEqual(metrics.theta_displacement, .5)
            self.assertAlmostEqual(metrics.relative_loss_reduction, .2)
            self.assertAlmostEqual(norm2([3, 4]), 5.0)
            clone = trace.clone()
        self.assertTrue(trace.closed)
        self.assertEqual(snapshot.theta, (.3, .4))
        with clone:
            self.assertEqual(clone.state(1).loss, .8)
        clone.close()  # idempotent
        with self.assertRaises(ClosedResourceError):
            trace.state(0)

        with Trace.create(run_id="zero", variable_id="y", dataset_id="d",
                          source_engine="test", source_revision="1", loss_definition="mse",
                          parameter_count=1, state_capacity=1) as zero:
            zero.append_state(k=0, loss=0.0)
            zero.seal()
            self.assertEqual(zero.state(0).loss, 0.0)
            self.assertEqual(zero.state(0).present & 1, 1)
        with Trace.create(run_id="missing", variable_id="y", dataset_id="d",
                          source_engine="test", source_revision="1", loss_definition="mse",
                          parameter_count=1, state_capacity=1) as missing:
            missing.append_state(k=0)
            missing.seal()
            self.assertIsNone(missing.state(0).loss)
            self.assertEqual(missing.state(0).present & 1, 0)

    def test_03_m03_observational_classification(self):
        with frozen("m03") as trace:
            start = classify_regime(trace, 0)
            directed = classify_regime(trace, 1)
            frontier = detect_frontier(trace, 0)
            self.assertEqual(start.profile_id, "legacy_r_0_1_0")
            self.assertEqual(start.rule_id, "inicio_no_diagnosticable")
            self.assertEqual(directed.rule_id, "descenso_dirigido")
            self.assertEqual(frontier.event, 1)
            self.assertEqual(frontier.rule_id, "inicio_no_diagnosticable")

    def test_04_m04_deep_owned_base(self):
        with LearnedBase.create(system_id="BO-PIURA", variable_capacity=1,
                                description="test") as base:
            with frozen("base-copy") as trace:
                base.add(trace, observed_base_id="BO-PIURA",
                         observed_source_id="sensor", observed_units="C",
                         observed_clock_id="seconds", learning_clock_id="k")
            self.assertEqual(base.count(), 1)
            self.assertEqual(base.find("variable-y"), 0)
            self.assertIsNone(base.find("unknown"))
            info = base.info(0)
            self.assertEqual((info.parameter_count, info.state_count), (2, 2))
            self.assertEqual(info.observed_units, "C")
            self.assertEqual(info.run_id, "base-copy")
            self.assertEqual(base.metadata("system_id"), "BO-PIURA")
            base.seal()
            self.assertTrue(base.sealed)

    def test_05_m05_comparable_and_mismatch(self):
        with frozen("baseline", .8) as baseline, frozen("candidate", .6) as candidate:
            b = evaluation_case(baseline)
            c = evaluation_case(candidate, policy="observed")
            report = evaluate_offline(b, c)
            self.assertEqual(report.comparability, COMPARABLE)
            self.assertTrue(report.comparable)
            self.assertFalse(report.equivalence_tested)
            self.assertEqual(report.mismatch_reasons, 0)
            self.assertAlmostEqual(report.descriptive_difference, .2)
            self.assertAlmostEqual(report.relative_difference, .25)

            mismatched = evaluate_offline(b, evaluation_case(candidate, seed=42))
            self.assertEqual(mismatched.comparability, NO_COMPARABLE)
            self.assertEqual(mismatched.mismatch_reasons, 1 << 11)
            self.assertIsNone(mismatched.descriptive_difference)
            self.assertIsNone(mismatched.relative_difference)

            different_budget = evaluate_offline(b, evaluation_case(candidate, budget=3))
            self.assertEqual(different_budget.comparability, NO_COMPARABLE)
            self.assertEqual(different_budget.mismatch_reasons, 1 << 9)

            different_cohort = evaluate_offline(b, evaluation_case(candidate, cohort="b"))
            self.assertEqual(different_cohort.mismatch_reasons, 1 << 5)

    def test_06_missing_final_and_zero_baseline(self):
        with frozen("no-final", None) as missing, frozen("with-final", .6) as candidate:
            report = evaluate_offline(evaluation_case(missing), evaluation_case(candidate))
            self.assertEqual(report.comparability, INSUFFICIENT_DATA)
            self.assertIsNone(report.baseline_final_loss)
            self.assertIsNone(report.descriptive_difference)
        with frozen("zero", 0.0) as baseline, frozen("candidate", .6) as candidate:
            report = evaluate_offline(evaluation_case(baseline), evaluation_case(candidate))
            self.assertEqual(report.comparability, COMPARABLE)
            self.assertEqual(report.baseline_final_loss, 0.0)
            self.assertAlmostEqual(report.descriptive_difference, -.6)
            self.assertIsNone(report.relative_difference)

    def test_07_invalid_inputs_atomicity_and_serial_calls(self):
        with frozen("sealed") as trace:
            with self.assertRaises(VmarMLError) as error:
                trace.append_state(k=2, loss=.5)
            self.assertEqual(error.exception.status, 6)
            self.assertEqual(trace.counts(), (2, 1, 2))
        with self.assertRaises(ValueError):
            Trace.create(run_id="null\x00hidden", variable_id="y", dataset_id="d",
                         source_engine="t", source_revision="1", loss_definition="mse",
                         parameter_count=1, state_capacity=1)
        with self.assertRaises(ValueError):
            Trace.create(run_id="bad", variable_id="y", dataset_id="d",
                         source_engine="t", source_revision="1", loss_definition="mse",
                         parameter_count=-1, state_capacity=1)
        with ThreadPoolExecutor(max_workers=3) as pool:
            norms = list(pool.map(lambda x: norm2([x, 4]), range(1, 10)))
        self.assertEqual(len(norms), 9)
        self.assertTrue(all(math.isfinite(x) for x in norms))

    def test_08_versioned_shared_library_and_symlink(self):
        # Use the real native library, not a mock. Exercise versioned CMake names.
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            if sys.platform == "darwin":
                versioned = root / "libvmar_ml.0.1.0.dylib"
                alias = root / "libvmar_ml.dylib"
            elif sys.platform.startswith("linux"):
                versioned = root / "libvmar_ml.so.0.1.0"
                alias = root / "libvmar_ml.so"
            else:
                self.skipTest("POSIX shared-library naming test")
            shutil.copyfile(Path(self.library).resolve(strict=True), versioned)
            alias.symlink_to(versioned.name)
            native = get_native(versioned)
            self.assertIs(native, get_native(alias))
            self.assertAlmostEqual(norm2([3, 4], library_path=alias), 5.0)
            invalid = root / "libvmar_ml.so.invalid"
            shutil.copyfile(versioned, invalid)
            with self.assertRaises(LibraryNotFoundError):
                get_native(invalid)


if __name__ == "__main__":
    unittest.main()
