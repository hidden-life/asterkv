# WAL Sequence Validation
AsterKV validates WAL sequence numbers before recovery replay.

## Scope
The validator checks that WAL records are strictly ordered.

Expected order:
```text
1, 2, 3, ...
```

## Failure cases
The validator detects:
```text
duplicate_sequence
sequence_gap
sequence_out_of_order
```

## Reader integration
`readRecordsFromFile(...)` validates sequence order after parsing all records.

If sequence validation fails, the function returns a recovery diagnostic status.

## Replay integration
`replayRecords(...)` validates the full record list before applying mutations.

This prevents partial replay when the WAL sequence order is invalid.

## Current limitation
The default expected first sequence number is `1`.

Future snapshot-based recovery may validate WAL tails starting from a later
sequence number.
