#include <asterkv/snapshot/snapshot_record.h>

#include <utility>

namespace AsterKV::Snapshot {
    std::string_view snapshotRecordTypeToString(SnapshotRecordType type) noexcept {
        switch (type) {
            case SnapshotRecordType::Header:
                return "header";
            case SnapshotRecordType::Entry:
                return "entry";
        }

        return "unknown";
    }

    Core::Result<SnapshotRecordType> snapshotRecordTypeFromString(std::string_view value) {
        if (value == "header") {
            return Core::Result<SnapshotRecordType>::success(SnapshotRecordType::Header);
        }

        if (value == "entry") {
            return Core::Result<SnapshotRecordType>::success(SnapshotRecordType::Entry);
        }

        return Core::Result<SnapshotRecordType>::failure(
            Core::Status::invalidArgument("unknown snapshot record type")
        );
    }

    SnapshotRecord makeSnapshotHeaderRecord(SnapshotWalSequenceNumber lastWalSequenceNumber,
        SnapshotEntryCount entryCount) {
        SnapshotRecord record;
        record.type = SnapshotRecordType::Header;
        record.lastWalSequenceNumber = lastWalSequenceNumber;
        record.entryCount = entryCount;

        return record;
    }

    SnapshotRecord makeSnapshotEntryRecord(std::string key, std::string value) {
        SnapshotRecord record;
        record.type = SnapshotRecordType::Entry;
        record.key = std::move(key);
        record.value = std::move(value);

        return record;
    }

    Core::Status validateRecord(const SnapshotRecord &record) {
        switch (record.type) {
            case SnapshotRecordType::Header:
                if (!record.key.empty() || !record.value.empty()) {
                    return Core::Status::invalidArgument(
                        "snapshot header record must not contain key or value"
                    );
                }

                return Core::Status::ok();

            case SnapshotRecordType::Entry:
                if (record.lastWalSequenceNumber != 0 || record.entryCount != 0) {
                    return Core::Status::invalidArgument(
                        "snapshot entry record must contain header metadata"
                    );
                }

                if (record.key.empty()) {
                    return Core::Status::invalidArgument(
                        "snapshot entry key must not be empty"
                    );
                }

                if (record.value.empty()) {
                    return Core::Status::invalidArgument(
                        "snapshot entry value must not be empty"
                    );
                }

                return Core::Status::ok();
        }

        return Core::Status::invalidArgument("unknown snapshot record type");
    }
}
