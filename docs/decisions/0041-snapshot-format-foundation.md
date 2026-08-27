# ADR 0041: Snapshot Format Foundation

## Status

Accepted.

## Context

AsterKV has a WAL foundation with fsync policy, checksums, recovery diagnostics, and sequence validation.

WAL-only recovery grows linearly with the number of records.

Snapshots are needed to store a compact representation of current storage state and to limit WAL replay length.

## Decision

AsterKV introduces a new `AsterKV::Snapshot` module.

The first snapshot format is:

```text
AKVSNAP1
```

The format supports two record types:
```text
header
entry
```

Header records store:
```text
last_wal_sequence
entry_count
```

Entry records store:
```text
key
value
```

Keys and values are hex-encoded.

Each record has a CRC32 checksum.

## Consequences
Snapshot data has a versioned serialization foundation.

Future work can implement:
- snapshot file writer;
- snapshot file reader;
- snapshot recovery;
- WAL tail replay after snapshot;
- WAL compaction.

This step does not integrate snapshots into `asterd`.
