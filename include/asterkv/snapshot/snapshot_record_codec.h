#ifndef ASTERKV_SNAPSHOT_SNAPSHOT_RECORD_CODEC_H
#define ASTERKV_SNAPSHOT_SNAPSHOT_RECORD_CODEC_H

#include <asterkv/core/result.h>
#include <asterkv/snapshot/snapshot_record.h>

#include <string>
#include <string_view>

namespace AsterKV::Snapshot {
    constexpr std::string_view currentSnapshotRecordFormatVersion = "AKVSNAP1";

    [[nodiscard]] Core::Result<std::string> serialize(const SnapshotRecord &record);

    [[nodiscard]] Core::Result<SnapshotRecord> deserialize(std::string_view serialized);
}

#endif //ASTERKV_SNAPSHOT_SNAPSHOT_RECORD_CODEC_H
