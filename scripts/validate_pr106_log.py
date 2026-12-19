#!/usr/bin/env python3
"""Validate the PR #106 bench log tri-state gate (standard library only)."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

DEFAULT_LOG = "docs/test-logs/PR106_INTEGRATED_BENCH_TEMPLATE.json"
BASELINE_PREFIX = "stock_v16_baseline."
M55_PREFIX = "m55_build_edge_cases."

def get_path(data: dict, dotted_path: str):
    value: Any = data
    for part in dotted_path.split("."):
        if not isinstance(value, dict) or part not in value:
            return None
        value = value[part]
    return value


def path_exists(data: dict, dotted_path: str) -> bool:
    value: Any = data
    for part in dotted_path.split("."):
        if not isinstance(value, dict) or part not in value:
            return False
        value = value[part]
    return True


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Validate PR #106 tri-state test log and release gate."
    )
    parser.add_argument(
        "path",
        nargs="?",
        default=DEFAULT_LOG,
        help=f"JSON test log (default: {DEFAULT_LOG})",
    )
    parser.add_argument(
        "--mode",
        choices=("integrated", "v16-baseline"),
        default="integrated",
        help="integrated validates V16 + M55; v16-baseline validates only stock V16",
    )
    return parser.parse_args()


def in_scope(path: str, mode: str) -> bool:
    if mode == "v16-baseline":
        return path.startswith(BASELINE_PREFIX)
    return path.startswith((BASELINE_PREFIX, M55_PREFIX))


def sections_for_mode(mode: str):
    if mode == "v16-baseline":
        return (("stock_v16_baseline", BASELINE_PREFIX),)
    return (
        ("stock_v16_baseline", BASELINE_PREFIX),
        ("m55_build_edge_cases", M55_PREFIX),
    )


def main() -> int:
    args = parse_args()
    log_path = Path(args.path)

    try:
        data = json.loads(log_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot read valid JSON from {log_path}: {exc}", file=sys.stderr)
        return 2

    if not isinstance(data, dict):
        print("ERROR: top-level JSON value must be an object", file=sys.stderr)
        return 2

    gate = data.get("gate")
    if not isinstance(gate, dict):
        print("ERROR: missing object gate", file=sys.stderr)
        return 2

    schema_errors: list[str] = []
    def read_path_list(field: str) -> list[str]:
        raw = gate.get(field)
        if not isinstance(raw, list):
            schema_errors.append(f"gate.{field} must be a JSON array")
            return []
        if not raw:
            schema_errors.append(f"gate.{field} must not be empty")
        values: list[str] = []
        seen: set[str] = set()
        for index, item in enumerate(raw):
            if not isinstance(item, str) or not item:
                schema_errors.append(f"gate.{field}[{index}] must be a non-empty string")
                continue
            if item in seen:
                schema_errors.append(f"gate.{field} contains duplicate path: {item}")
                continue
            seen.add(item)
            if not path_exists(data, item):
                schema_errors.append(f"gate.{field} references missing path: {item}")
                continue
            if not item.startswith((BASELINE_PREFIX, M55_PREFIX)):
                schema_errors.append(f"gate.{field} contains out-of-scope path: {item}")
                continue
            values.append(item)
        return [p for p in values if in_scope(p, args.mode)]

    required_paths = read_path_list("required_paths")
    observation_paths = read_path_list("required_observation_paths")
    veto_paths = read_path_list("veto_paths")

    failures: set[str] = set()
    untested: set[str] = set()
    errors: list[str] = list(schema_errors)

    # Positive requirements: true = proven conformant, false = tested failure.
    for path in required_paths:
        value = get_path(data, path)
        if value is False:
            failures.add(path)
        elif value is None:
            untested.add(path)
        elif value is not True:
            errors.append(f"{path}: expected true/false/null, got {type(value).__name__}")

    # Defect observations: true = defect observed (veto); false = tested clean.
    # A required observation is still unproven while null.
    observation_set = set(observation_paths)
    for path in observation_paths:
        value = get_path(data, path)
        if value is True:
            failures.add(path)
        elif value is None:
            untested.add(path)
        elif value is not False:
            errors.append(f"{path}: expected true/false/null, got {type(value).__name__}")

    # A veto path is blocking only when true. False is a clean observation.
    for path in veto_paths:
        value = get_path(data, path)
        if value is True:
            failures.add(path)
        elif value is None:
            untested.add(path)
        elif value is not False:
            errors.append(f"{path}: expected true/false/null, got {type(value).__name__}")

    # A section marked PASS must have every in-scope mandatory result field
    # populated and conformant (positive requirements true, defect observations false).
    positive_set = set(required_paths)
    for section_name, prefix in sections_for_mode(args.mode):
        section = data.get(section_name)
        if not isinstance(section, dict):
            continue
        for subsection_name, subsection in section.items():
            if not isinstance(subsection, dict) or subsection.get("status") != "PASS":
                continue
            subsection_path = f"{prefix}{subsection_name}"
            scoped_paths = [
                p for p in (positive_set | observation_set | set(veto_paths))
                if p.startswith(subsection_path + ".")
            ]
            for result_path in scoped_paths:
                value = get_path(data, result_path)
                expected = True if result_path in positive_set else False
                if value is None:
                    errors.append(f"{subsection_path}: PASS but {result_path} is null/missing")
                elif value is not expected:
                    errors.append(
                        f"{subsection_path}: PASS but {result_path} is {value!r}; expected {expected}"
                    )

    # Verify UNTESTED sections do not contain successful result flags.
    # Setup booleans (e.g. BLE disabled) are intentionally excluded.
    sections = (
        ("stock_v16_baseline", BASELINE_PREFIX),
        ("m55_build_edge_cases", M55_PREFIX),
    )
    for section_name, prefix in sections:
        if args.mode == "v16-baseline" and section_name != "stock_v16_baseline":
            continue
        section = data.get(section_name)
        if not isinstance(section, dict):
            continue
        for subsection_name, subsection in section.items():
            if not isinstance(subsection, dict) or subsection.get("status") != "UNTESTED":
                continue
            subsection_path = f"{prefix}{subsection_name}"
            result_paths = (
                set(required_paths) | observation_set | set(veto_paths)
            )
            for result_path in result_paths:
                if result_path.startswith(subsection_path + "."):
                    value = get_path(data, result_path)
                    if value is True:
                        errors.append(
                            f"{result_path}: true result flag inside status UNTESTED"
                        )
                    if result_path in failures:
                        errors.append(
                            f"{result_path}: blocking failure/veto conflicts with status UNTESTED"
                        )

    # Provenance is mandatory for a conditional pass. V16 and M55 evidence
    # are kept separate and are never inferred from one another.
    meta = data.get("meta", {})
    provenance_fields = (
        ("baseline_source_ref", "baseline_build_or_capture_ref")
        if args.mode == "v16-baseline"
        else (
            "baseline_source_ref",
            "baseline_build_or_capture_ref",
            "implementation_source_ref",
            "implementation_build_ref",
        )
    )
    missing_provenance = [
        f"meta.{field}" for field in provenance_fields
        if not isinstance(meta, dict) or not isinstance(meta.get(field), str) or not meta.get(field).strip()
    ]
    untested.update(missing_provenance)

    if not isinstance(meta, dict):
        errors.append("meta must be a JSON object")
    else:
        baseline_firmware = meta.get("baseline_firmware")
        if not isinstance(baseline_firmware, str) or not baseline_firmware.startswith("stock-V16"):
            errors.append("meta.baseline_firmware must identify stock V16")
        if args.mode == "integrated":
            implementation_firmware = meta.get("implementation_firmware")
            if not isinstance(implementation_firmware, str) or not implementation_firmware.startswith("M55"):
                errors.append("meta.implementation_firmware must identify the M55 build under test")

    expected_verdict = (
        "HOLD" if failures or untested else "CONDITIONAL_PASS"
    )
    actual_verdict = gate.get("verdict")
    blocking_items = gate.get("blocking_items")
    if not isinstance(blocking_items, list) or any(not isinstance(x, str) for x in blocking_items):
        errors.append("gate.blocking_items must be an array of strings")
        blocking_items = []
    elif len(blocking_items) != len(set(blocking_items)):
        errors.append("gate.blocking_items contains duplicate paths")

    missing_blocks = failures - set(blocking_items)
    stale_blocks = set(blocking_items) - failures
    if missing_blocks:
        errors.append(
            "missing gate.blocking_items: " + ", ".join(sorted(missing_blocks))
        )
    if stale_blocks:
        errors.append(
            "stale/unjustified gate.blocking_items: " + ", ".join(sorted(stale_blocks))
        )
    if actual_verdict != expected_verdict:
        errors.append(
            f"gate.verdict is {actual_verdict!r}; expected {expected_verdict!r}"
        )

    recorded_unproven = gate.get("unproven_items")
    if not isinstance(recorded_unproven, list) or any(not isinstance(x, str) for x in recorded_unproven):
        errors.append("gate.unproven_items must be an array of strings")
        recorded_unproven = []
    elif len(recorded_unproven) != len(set(recorded_unproven)):
        errors.append("gate.unproven_items contains duplicate paths")
    # A path cannot simultaneously be a proven blocker and be labelled
    # unproven. Catch this even when the subsection status is not UNTESTED.
    contradictory_unproven = failures & set(recorded_unproven)
    for path in sorted(contradictory_unproven):
        errors.append(
            f"{path}: blocking failure/veto also appears in gate.unproven_items"
        )

    # In V16 mode, ignore M55-only unproven entries already present in the
    # integrated template; compare only baseline entries and required provenance.
    relevant_recorded = {
        item for item in recorded_unproven
        if isinstance(item, str) and (
            in_scope(item, args.mode)
            or item.startswith("meta.baseline_")
            or (args.mode == "integrated" and item.startswith("meta.implementation_"))
        )
    }
    missing_unproven = untested - relevant_recorded
    stale_unproven = relevant_recorded - untested
    if missing_unproven:
        errors.append("missing gate.unproven_items: " + ", ".join(sorted(missing_unproven)))
    if stale_unproven:
        errors.append("stale gate.unproven_items: " + ", ".join(sorted(stale_unproven)))

    print(f"MODE: {args.mode}")
    print(f"FAILURES / VETOES ({len(failures)}): {sorted(failures)}")
    print(f"UNTESTED / NULL ({len(untested)}): {len(untested)}")
    for item in sorted(untested):
        print(f"  - {item}")
    if errors:
        print("GATE CHECK FAILED:")
        for error in errors:
            print(f"  - {error}")
        return 1

    print(f"GATE CHECK OK -> {actual_verdict}")
    if actual_verdict == "CONDITIONAL_PASS":
        print("NOTE: CONDITIONAL_PASS is not merge or flash authorization.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
