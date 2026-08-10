# WAL Recovery Diagnostics

AsterKV WAL recovery reports structured diagnostics for read and replay failures.

## Scope

This feature improves fail-fast recovery errors.

It does not add partial recovery or repair mode.

## Recovery policy

Current supported policy:

```text
fail_fast
```

`fail_fast` stops recovery on the first read, parse, checksum, or replay error.

## Failure kinds
Supported diagnostic kinds:
```text
invalid_path
open_failed
read_failed
empty_record_line
record_parse_failed
record_replay_failed
```

## Diagnostic fields
A diagnostic can include:
```text
kind
file path
line number
sequence number
message
raw line
```

## Sequence diagnostics

WAL sequence validation reports diagnostics when records are duplicated, skipped, or out of order.

Examples:

```text
WAL recovery failed: kind=sequence_gap path=/tmp/asterkv.wal line=2 sequence=3: WAL sequence gap

## Example
```text
WAL recovery failed: kind=record_parse_failed path=/tmp/asterkv.wal line=1 raw="AKVWAL2 ..." WAL record checksum mismatch
WAL recovery failed: kind=duplicate_sequence line=2 sequence=1: duplicate WAL sequence number
```

## Current behavior
`readRecordsFromFile(...)` still returns:
```text
Core::Result<std::vector<WalRecord>>
```

On failure, the returned `Status` message contains the formatted recovery diagnostic.

## Non-goals
This step does not add:
- skip bad lines;
- partial recovery;
- WAL repair;
- recovery reports persisted to disk;
- admin recovery commands.
