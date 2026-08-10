#include <asterkv/wal/wal_sequence_validator.h>
#include <asterkv/wal/wal_recovery_diagnostic.h>

namespace AsterKV::Wal {
    namespace {
        [[nodiscard]] Core::Status makeSequenceDiagnosticStatus(
            WalRecoveryFailureKind kind,
            std::string_view filePath,
            std::size_t lineNumber,
            WalSequenceNumber sequenceNumber,
            std::string message
        ) {
            WalRecoveryDiagnostic diagnostic;
            diagnostic.kind = kind;
            diagnostic.filePath = std::string {filePath};
            diagnostic.lineNumber = lineNumber;
            diagnostic.sequenceNumber = sequenceNumber;
            diagnostic.message = std::move(message);

            return makeWalRecoveryDiagnosticStatus(diagnostic);
        }
    }

    Core::Status validateWalSequenceOrder(
        const std::vector<WalRecord> &records,
        std::string_view filePath,
        WalSequenceValidationOptions options) {
        if (options.expectedFirstSequenceNumber == 0) {
            return Core::Status::invalidArgument("expected first WAL sequence number must be greater than zero");
        }

        if (records.empty()) {
            return Core::Status::ok();
        }

        WalSequenceNumber expected = options.expectedFirstSequenceNumber;
        WalSequenceNumber previous = 0;
        bool hasPrevious = false;

        for (std::size_t idx = 0; idx < records.size(); ++idx) {
            const WalRecord &record = records[idx];
            const Core::Status validationStatus = validateWalRecord(record);
            if (!validationStatus.isOk()) {
                return validationStatus;
            }

            const std::size_t lineNumber = idx + 1;

            if (record.sequenceNumber == expected) {
                previous = record.sequenceNumber;
                hasPrevious = true;
                ++expected;

                continue;
            }

            if (hasPrevious && record.sequenceNumber == previous) {
                return makeSequenceDiagnosticStatus(
                    WalRecoveryFailureKind::DuplicateSequence,
                    filePath,
                    lineNumber,
                    record.sequenceNumber,
                    "duplicate WAL sequence number"
                );
            }

            if (record.sequenceNumber > expected) {
                return makeSequenceDiagnosticStatus(
                    WalRecoveryFailureKind::SequenceGap,
                    filePath,
                    lineNumber,
                    record.sequenceNumber,
                    "WAL sequence gap"
                );
            }

            return makeSequenceDiagnosticStatus(
                WalRecoveryFailureKind::SequenceOutOfOrder,
                filePath,
                lineNumber,
                record.sequenceNumber,
                "WAL sequence number is out of order"
            );
        }

        return Core::Status::ok();
    }
}
