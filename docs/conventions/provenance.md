# M55 — Provenance and Software Release Convention

Date: 22 December 2026
Status: Shared documentation convention / review draft

This document defines shared status values for historical evidence and software release eligibility in the M55 project. It does not itself verify any module fact or authorize production implementation.

## 1. Provenance enum

The allowed values of `provenance.status` are:

| Status | Meaning |
|---|---|
| `verified` | Directly supported by an identifiable source or reproducible verification. |
| `inferred` | Technical interpretation based on available evidence. |
| `unverified` | A claim or property for which verification is still missing. |
| `unknown` | Insufficient information exists to classify the property substantively. |

These values are mutually exclusive labels, not an ordered confidence score. Do not silently promote one status to another.

## 2. Application rules

- Every port has its own `provenance` block containing `status`, `source`, and optionally `note`.
- A module-level status never replaces the status of an individual port.
- `source` points to a concrete, traceable source or remains `null`.
- A source reference should identify the document and, where possible, revision, page, drawing, figure or section.
- A claim supported by inference must remain `inferred`; do not label it `verified` merely because it is plausible or implemented.
- Software tests can verify software behavior, but do not by themselves establish historical hardware behavior.

## 3. Software release status is separate

`engine_status` is a separate software-release field and is not part of the `provenance.status` enum.

For this contract family:

- `blocked` means implementation or release in the C engine is not permitted until the block is explicitly lifted through review.
- A historical status of `verified` does not automatically change `engine_status`.
- A software implementation or passing unit test does not automatically change historical provenance.
- Release eligibility must be explicit; absence of a block is not implicit approval.

Recommended representation:

```yaml
provenance:
  status: "unverified"
  source: null
  note: "Historical confirmation pending"

engine_status: "blocked"
release_allowed: false
```

The example is a status pattern, not a claim about a particular module.

## 4. Interfaces do not prove electrical compatibility

A matching `interface_id` identifies a logical connection between ports. It does not prove that the ports are electrically compatible.

A validator must not infer voltage, polarity, scale, impedance, coupling, signal domain compatibility or conversion behavior from `interface_id` alone.

While `conversion_contract_id` is `null`, the conversion and electrical compatibility contract is unresolved. The validator must report the interface as linked-but-unverified rather than treating it as executable proof of compatibility.

A non-null `conversion_contract_id` must resolve to a separately reviewed contract that specifies units, reference values, direction, conversion equation, valid range, error behavior and provenance.

## 5. Change discipline

Changes to these status definitions require review because module contracts depend on them. Do not add informal aliases such as `confirmed`, `pending` or `unsupported` to `provenance.status`; use the defined enum and keep software release state separate.
