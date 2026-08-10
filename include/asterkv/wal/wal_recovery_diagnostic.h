#ifndef ASTERKV_WAL_WAL_RECOVERY_DIAGNOSTIC_H
#define ASTERKV_WAL_WAL_RECOVERY_DIAGNOSTIC_H

#include <string_view>
#include <string>
#include <cstddef>

#include <asterkv/core/result.h>
#include <asterkv/core/status.h>
#include <asterkv/wal/wal_record.h>

namespace AsterKV::Wal {
    enum class WalRecoveryPolicy {
        FailFast,
    };

    [[nodiscard]] std::string_view walRecoveryPolicyToString(WalRecoveryPolicy policy) noexcept;

    [[nodiscard]] Core::Result<WalRecoveryPolicy> walRecoveryPolicyFromString(std::string_view value);

    enum class WalRecoveryFailureKind {
        InvalidPath,
        OpenFailed,
        ReadFailed,
        EmptyRecordLine,
        RecordParseFailed,
        RecordReplayFailed,
        DuplicateSequence,
        SequenceGap,
        SequenceOutOfOrder,
    };

    [[nodiscard]] std::string_view walRecoveryFailureKindToString(WalRecoveryFailureKind kind) noexcept;

    struct WalRecoveryOptions final {
        WalRecoveryPolicy policy = WalRecoveryPolicy::FailFast;
    };

    struct WalRecoveryDiagnostic final {
        WalRecoveryFailureKind kind = WalRecoveryFailureKind::RecordParseFailed;
        std::string filePath;
        std::size_t lineNumber = 0;
        WalSequenceNumber sequenceNumber = 0;
        std::string message;
        std::string rawLine;
    };

    [[nodiscard]] std::string formatWalRecoveryDiagnostic(const WalRecoveryDiagnostic &diagnostic);

    [[nodiscard]] Core::Status makeWalRecoveryDiagnosticStatus(const WalRecoveryDiagnostic &diagnostic);
}

#endif //ASTERKV_WAL_WAL_RECOVERY_DIAGNOSTIC_H
