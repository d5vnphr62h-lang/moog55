#!/usr/bin/env python3
"""Regression tests for the PR #106 bench-log validator."""
from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VALIDATOR = ROOT / "scripts" / "validate_pr106_log.py"
TEMPLATE = ROOT / "docs" / "test-logs" / "PR106_INTEGRATED_BENCH_TEMPLATE.json"


class ValidatorRegressionTests(unittest.TestCase):
    def run_log(self, payload):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "case.json"
            path.write_text(json.dumps(payload), encoding="utf-8")
            return subprocess.run(
                [sys.executable, str(VALIDATOR), str(path)],
                cwd=ROOT, capture_output=True, text=True, check=False,
            )

    def template(self):
        return json.loads(TEMPLATE.read_text(encoding="utf-8"))

    def test_current_template_is_consistent_hold(self):
        result = self.run_log(self.template())
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("GATE CHECK OK -> HOLD", result.stdout)

    def test_non_object_root_is_rejected_cleanly(self):
        result = self.run_log([])
        self.assertEqual(result.returncode, 2)
        self.assertIn("top-level JSON value must be an object", result.stderr)

    def test_missing_path_reference_is_rejected(self):
        data = self.template()
        data["gate"]["required_paths"].append("m55_build_edge_cases.midi_echo.not_a_real_test")
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("references missing path", result.stdout)

    def test_wrong_gate_list_type_is_rejected(self):
        data = self.template()
        data["gate"]["veto_paths"] = "not-an-array"
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("gate.veto_paths must be a JSON array", result.stdout)

    def test_required_false_is_blocking_in_a_completed_section(self):
        data = self.template()
        path = data["gate"]["required_paths"][0]
        section, subsection, field = path.split(".")
        prefix = f"{section}.{subsection}."
        section_paths = [
            item for item in data["gate"]["required_paths"]
            if item.startswith(prefix)
        ]
        for item in section_paths:
            _, _, item_field = item.split(".")
            data[section][subsection][item_field] = True
            if item in data["gate"]["unproven_items"]:
                data["gate"]["unproven_items"].remove(item)
        data[section][subsection][field] = False
        data[section][subsection]["status"] = "FAIL"
        data["gate"]["blocking_items"] = [path]
        result = self.run_log(data)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("GATE CHECK OK -> HOLD", result.stdout)

    def test_true_veto_must_be_recorded_as_blocking(self):
        data = self.template()
        path = data["gate"]["veto_paths"][0]
        section, subsection, field = path.split(".")
        data[section][subsection][field] = True
        data[section][subsection]["stuck_notes"] = False
        data[section][subsection]["status"] = "PASS"
        data["gate"]["blocking_items"] = [path]
        data["gate"]["unproven_items"].remove(path)
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("FAILURES / VETOES (1)", result.stdout)
        self.assertIn(path, result.stdout)
        self.assertNotIn("missing gate.blocking_items", result.stdout)

    def test_blocking_veto_cannot_be_marked_untested(self):
        data = self.template()
        path = data["gate"]["veto_paths"][0]
        section, subsection, field = path.split(".")
        data[section][subsection][field] = True
        data[section][subsection]["status"] = "UNTESTED"
        data["gate"]["blocking_items"] = [path]
        data["gate"]["unproven_items"].append(path)
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("blocking failure/veto conflicts with status UNTESTED", result.stdout)
        self.assertIn("blocking failure/veto also appears in gate.unproven_items", result.stdout)

    def test_blocking_positive_failure_cannot_remain_unproven(self):
        data = self.template()
        path = data["gate"]["required_paths"][0]
        section, subsection, field = path.split(".")
        data[section][subsection][field] = False
        data["gate"]["blocking_items"] = [path]
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("blocking failure/veto also appears in gate.unproven_items", result.stdout)

    def test_pass_section_cannot_contain_null_mandatory_result(self):
        data = self.template()
        data["m55_build_edge_cases"]["cc_input"]["status"] = "PASS"
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("PASS but", result.stdout)

    def test_untested_section_cannot_claim_success(self):
        data = self.template()
        data["m55_build_edge_cases"]["cc_input"]["channel16_cc40_to_54_mapping_host_pass"] = True
        result = self.run_log(data)
        self.assertEqual(result.returncode, 1)
        self.assertIn("true result flag inside status UNTESTED", result.stdout)


if __name__ == "__main__":
    unittest.main()
