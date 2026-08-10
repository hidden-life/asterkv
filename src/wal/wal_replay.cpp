#include <asterkv/wal/wal_replay.h>
#include <asterkv/wal/wal_file_reader.h>
#include <asterkv/wal/wal_sequence_validator.h>

namespace AsterKV::Wal {
    namespace {
        [[nodiscard]] Core::Status makeReplayDiagnosticStatus(
            const WalRecord &record,
            const Core::Status &status
        ) {
            WalRecoveryDiagnostic diagnostic;
            diagnostic.kind = WalRecoveryFailureKind::RecordReplayFailed;
            diagnostic.sequenceNumber = record.sequenceNumber;
            diagnostic.message = status.message();

            return makeWalRecoveryDiagnosticStatus(diagnostic);
        }
    }

    Core::Status replayRecord(const WalRecord &record, WalReplayTarget &target) {
        const Core::Status validationStatus = validateWalRecord(record);
        if (!validationStatus.isOk()) {
            return validationStatus;
        }

        switch (record.type) {
            case WalRecordType::Set:
                return target.set(record.key, record.value);

            case WalRecordType::Del:
                return target.del(record.key);
        }

        return Core::Status::invalidArgument("unknown WAL record type");
    }

    Core::Status replayRecords(const std::vector<WalRecord> &records, WalReplayTarget &target) {
        const Core::Status sequenceStatus = validateWalSequenceOrder(records);
        if (!sequenceStatus.isOk()) {
            return sequenceStatus;
        }

        for (const WalRecord &record : records) {
            const Core::Status status = replayRecord(record, target);
            if (!status.isOk()) {
                return makeReplayDiagnosticStatus(record, status);
            }
        }

        return Core::Status::ok();
    }

    Core::Status replayFile(std::string_view path, WalReplayTarget &target, WalRecoveryOptions options) {
        Core::Result<std::vector<WalRecord>> records = readRecordsFromFile(path, options);
        if (records.isError()) {
            return records.status();
        }

        return replayRecords(records.value(), target);
    }
}
