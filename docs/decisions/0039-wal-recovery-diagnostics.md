# ADR 0039: WAL Recovery Diagnostics and Fail-Fast Policy

## Status

Accepted.

## Context

AsterKV WAL records now include checksums through the `AKVWAL2` format.

When recovery fails, the system needs actionable diagnostics instead of generic parse errors.

## Decision

AsterKV adds structured WAL recovery diagnostics.

Recovery failures include:

- failure kind;
- WAL file path;
- line number when available;
- sequence number when available;
- raw line when available;
- underlying error message.

AsterKV explicitly models the current recovery policy as:

```text
fail_fast
```

## Consequences

Recovery errors are easier to debug.

Existing APIs remain compatible because diagnostics are surfaced through Core::Status.

Future recovery policies can build on this model:
- skip corrupted trailing record;
- stop before corrupted line;
- repair mode;
- recovery report generation.
