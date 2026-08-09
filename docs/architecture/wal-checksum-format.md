# Wal Checksum Format
AsterKV WAL records use checksums starting with the `AKVWAL2` format.

## Current format
```text
AKVWAL2 <sequence> <type> <key_hex> <value_hex> <checksum_hex>
```

Example:
```text
AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1
```

The checksum is calculated over the canonical payload:
```text
1 set 757365726e616d65 616c6578
```

## Checksum algorithm
AsterKV uses CRC32 for WAL record checksums.

The checksum is encoded as eight lowercase hexadecimal digits.

## Legacy format
The previous format remains readable:
```text
AKVWAL1 <sequence> <type> <key_hex> <value_hex>
```

`AKVWAL1` records do not contain checksums.

The writer emits `AKVWAL2` records.

The reader accepts both `AKVWAL1` and `AKVWAL2`.

## Validation
For `AKVWAL2`, deserialization validates:
- field count;
- checksum hex format;
- checksum match;
- sequence number;
- record type;
- key/value hex fields;
- logical WAL record rules.

## Recovery diagnostics
Checksum mismatch errors are reported through WAL recovery diagnostics.

For `AKVWAL2`, a checksum mismatch produces a `record_parse_failed` diagnostic
with the failing line number and raw WAL line.

## Scope
This step adds record-level checksum validation.

It does not add:
- WAL segment checksums;
- snapshots checksums;
- corruption repair;
- partial recovery policy;
- compaction.
