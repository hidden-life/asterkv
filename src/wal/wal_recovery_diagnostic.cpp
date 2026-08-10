#include <asterkv/wal/wal_recovery_diagnostic.h>

namespace AsterKV::Wal {
    namespace {
        constexpr std::size_t maxRawLineLength = 100;

        [[nodiscard]] std::string formatRawLine(std::string_view line) {
            if (line.empty()) {
                return {};
            }

            std::string out;
            out.reserve(line.size() + 16);
            if (line.size() <= maxRawLineLength) {
                out.append(line);

                return out;
            }

            out.append(line.substr(0, maxRawLineLength));
            out.append("...");

            return out;
        }

        [[nodiscard]] bool shouldUseUnavailableStatus(WalRecoveryFailureKind kind) noexcept {
            switch (kind) {
                case WalRecoveryFailureKind::OpenFailed:
                case WalRecoveryFailureKind::ReadFailed:
                    return true;

                case WalRecoveryFailureKind::EmptyRecordLine:
                case WalRecoveryFailureKind::InvalidPath:
                case WalRecoveryFailureKind::RecordParseFailed:
                case WalRecoveryFailureKind::RecordReplayFailed:
                case WalRecoveryFailureKind::DuplicateSequence:
                case WalRecoveryFailureKind::SequenceGap:
                case WalRecoveryFailureKind::SequenceOutOfOrder:
                    return false;
            }

            return false;
        }
    }

    std::string_view walRecoveryPolicyToString(WalRecoveryPolicy policy) noexcept {
        switch (policy) {
            case WalRecoveryPolicy::FailFast:
                return "fail_fast";
        }

        return "unknown";
    }

    Core::Result<WalRecoveryPolicy> walRecoveryPolicyFromString(std::string_view value) {
        if (value == "fail_fast") {
            return Core::Result<WalRecoveryPolicy>::success(WalRecoveryPolicy::FailFast);
        }

        return Core::Result<WalRecoveryPolicy>::failure(
            Core::Status::invalidArgument("unknown WAL recovery policy")
        );
    }

    std::string_view walRecoveryFailureKindToString(WalRecoveryFailureKind kind) noexcept {
        switch (kind) {
            case WalRecoveryFailureKind::InvalidPath:
                return "invalid_path";
            case WalRecoveryFailureKind::OpenFailed:
                return "open_failed";
            case WalRecoveryFailureKind::ReadFailed:
                return "read_failed";
            case WalRecoveryFailureKind::EmptyRecordLine:
                return "empty_record_line";
            case WalRecoveryFailureKind::RecordParseFailed:
                return "record_parse_failed";
            case WalRecoveryFailureKind::RecordReplayFailed:
                return "record_replay_failed";
            case WalRecoveryFailureKind::DuplicateSequence:
                return "duplicate_sequence";
            case WalRecoveryFailureKind::SequenceGap:
                return "sequence_gap";
            case WalRecoveryFailureKind::SequenceOutOfOrder:
                return "sequence_out_of_order";
        }

        return "unknown";
    }

    std::string formatWalRecoveryDiagnostic(const WalRecoveryDiagnostic &diagnostic) {
        std::string out = "WAL recovery failed";
        out.append(": kind=");
        out.append(walRecoveryFailureKindToString(diagnostic.kind));

        if (!diagnostic.filePath.empty()) {
            out.append(" path=");
            out.append(diagnostic.filePath);
        }

        if (diagnostic.lineNumber != 0) {
            out.append(" line=");
            out.append(std::to_string(diagnostic.lineNumber));
        }

        if (diagnostic.sequenceNumber != 0) {
            out.append(" sequence=");
            out.append(std::to_string(diagnostic.sequenceNumber));
        }

        if (!diagnostic.rawLine.empty()) {
            out.append(" raw=\"");
            out.append(formatRawLine(diagnostic.rawLine));
            out.push_back('"');
        }

        if (!diagnostic.message.empty()) {
            out.append(": ");
            out.append(diagnostic.message);
        }

        return out;
    }

    Core::Status makeWalRecoveryDiagnosticStatus(const WalRecoveryDiagnostic &diagnostic) {
        std::string message = formatWalRecoveryDiagnostic(diagnostic);
        if (shouldUseUnavailableStatus(diagnostic.kind)) {
            return Core::Status::unavailable(std::move(message));
        }

        return Core::Status::invalidArgument(std::move(message));
    }
}
