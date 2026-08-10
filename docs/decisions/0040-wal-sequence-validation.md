# ADR 0040: WAL Sequence Validation and Replay Safety

## Status

Accepted.

## Context

AsterKV WAL records contain sequence numbers.

Before this decision, recovery could parse valid records even when their sequence numbers were duplicated, skipped, or out of order.

That is unsafe because replaying such records may produce an incorrect recovered state.

## Decision

AsterKV validates WAL sequence order before replay.

The validator requires strict sequence order:

```text
1, 2, 3, ...
```

The validator reports structured diagnostics for:
- duplicate sequence numbers;
- sequence gaps;
- out-of-order sequence numbers.

`readRecordsFromFile(...)` validates sequence order after parsing.

`replayRecords(...)` validates sequence order before mutating the replay target.

## Consequences
Recovery is safer and fails before applying an invalid WAL.

This step preserves fail-fast behavior.

Future snapshot support can reuse the validator with a different expected first sequence number.

