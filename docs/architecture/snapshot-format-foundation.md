# Snapshot Format Foundation
AsterKV snapshot format foundation introduces a versioned snapshot record format.

## Scope
This step adds snapshot record model and serialization.

It does not add:
- snapshot file writer;
- snapshot file reader;
- startup recovery from snapshot;
- snapshot compaction;
- snapshot integration with `asterd`.

## Module
Snapshot format lives in:
```text
AsterKV::Snapshot
```

## Format version
Current snapshot record format:
```text
AKVSNAP1
```

## Header record
A snapshot header stores metadata about the snapshot:
```text
AKVSNAP1 header <last_wal_sequence> <entry_count> <checksum_hex>
```

Example:
```text
AKVSNAP1 header 3 2 54918c59
```

Fields:
```text
last_wal_sequence
entry_count
checksum_hex
```

`last_wal_sequence` identifies the last WAL sequence number represented by the snapshot.

Future recovery can use it to replay only WAL records after the snapshot point.

## Entry record
A snapshot entry stores one key-value pair:
```text
AKVSNAP1 entry <key_hex> <value_hex> <checksum_hex>
```

Example:
```text
AKVSNAP1 entry 757365726e616d65 616c6578 d60bdeef
```

Decoded:
```text
username alex
```

## Checksum
Each snapshot record line has a CRC32 checksum.

The checksum is calculated over the canonical payload without version and without
checksum.

Header payload example:
```text
header 3 2
```

Entry payload example:
```text
entry 757365726e616d65 616c6578
```

## Future work
Next steps will add:
- snapshot file writer;
- snapshot file reader;
- snapshot validation;
- startup recovery from snapshot plus WAL tail;
- WAL compaction after snapshot.
