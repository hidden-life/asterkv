## Status

Accepted.

## Context

AsterKV has a WAL record model, serialization, file writer, file reader, replay, WAL-backed storage, and fsync policy.

The next hardening step is detecting corrupted WAL record lines.

## Decision

AsterKV introduces a new WAL record format:

```text
AKVWAL2 <sequence> <type> <key_hex> <value_hex> <checksum_hex>
```

The checksum is CRC32 over the canonical payload:
```text
<sequence> <type> <key_hex> <value_hex>
```

The writer emits `AKVWAL2`.

The reader accepts both:

- `AKVWAL1`;
- `AKVWAL2`.

## Rationale

Record-level checksums allow the reader to detect line corruption before replay.

Keeping `AKVWAL1` readable avoids breaking existing WAL files created during earlier foundation steps.

CRC32 is not cryptographic, but it is appropriate for detecting accidental WAL corruption in this layer.

## Consequences

AsterKV can detect corrupted `AKVWAL2` record lines.

Future work can build recovery policy on top of this:
- fail-fast recovery;
- diagnostic reports;
- partial recovery options;
- segment-level validation.
