#ifndef ASTERKV_SNAPSHOT_SNAPSHOT_RECORD_H
#define ASTERKV_SNAPSHOT_SNAPSHOT_RECORD_H

#include <cstdint>
#include <string>
#include <string_view>

#include <asterkv/core/result.h>
#include <asterkv/core/status.h>

namespace AsterKV::Snapshot {
    using SnapshotWalSequenceNumber = std::uint64_t;
    using SnapshotEntryCount = std::uint64_t;

    enum class SnapshotRecordType {
        Header,
        Entry,
    };

    [[nodiscard]] std::string_view snapshotRecordTypeToString(SnapshotRecordType type) noexcept;

    [[nodiscard]] Core::Result<SnapshotRecordType> snapshotRecordTypeFromString(std::string_view value);

    struct SnapshotRecord final {
        SnapshotRecordType type = SnapshotRecordType::Entry;

        SnapshotWalSequenceNumber lastWalSequenceNumber = 0;
        SnapshotEntryCount entryCount = 0;

        std::string key;
        std::string value;
    };

    [[nodiscard]] SnapshotRecord makeSnapshotHeaderRecord(SnapshotWalSequenceNumber lastWalSequenceNumber, SnapshotEntryCount entryCount);
    [[nodiscard]] SnapshotRecord makeSnapshotEntryRecord(std::string key, std::string value);
    [[nodiscard]] Core::Status validateRecord(const SnapshotRecord &record);
}

#endif //ASTERKV_SNAPSHOT_SNAPSHOT_RECORD_H
