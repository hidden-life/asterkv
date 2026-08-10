#include <asterkv/wal/wal_recovery_diagnostic.h>

#include <iostream>
#include <string>

namespace {

[[nodiscard]] bool testPolicyToString() {
    return AsterKV::Wal::walRecoveryPolicyToString(
               AsterKV::Wal::WalRecoveryPolicy::FailFast) == "fail_fast";
}

[[nodiscard]] bool testParsesPolicy() {
    const auto policy =
        AsterKV::Wal::walRecoveryPolicyFromString("fail_fast");

    return policy.isOk() &&
           policy.value() == AsterKV::Wal::WalRecoveryPolicy::FailFast;
}

[[nodiscard]] bool testRejectsUnknownPolicy() {
    return AsterKV::Wal::walRecoveryPolicyFromString("skip_bad_lines")
        .isError();
}

[[nodiscard]] bool testFailureKindToString() {
    return AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::InvalidPath) ==
           "invalid_path" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::OpenFailed) ==
           "open_failed" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::ReadFailed) ==
           "read_failed" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::EmptyRecordLine) ==
           "empty_record_line" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::RecordParseFailed) ==
           "record_parse_failed" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::RecordReplayFailed) ==
           "record_replay_failed" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::DuplicateSequence) ==
           "duplicate_sequence" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::SequenceGap) ==
           "sequence_gap" &&
       AsterKV::Wal::walRecoveryFailureKindToString(
           AsterKV::Wal::WalRecoveryFailureKind::SequenceOutOfOrder) ==
           "sequence_out_of_order";
}

[[nodiscard]] bool testFormatsLineDiagnostic() {
    AsterKV::Wal::WalRecoveryDiagnostic diagnostic;
    diagnostic.kind =
        AsterKV::Wal::WalRecoveryFailureKind::RecordParseFailed;
    diagnostic.filePath = "/tmp/asterkv.wal";
    diagnostic.lineNumber = 7;
    diagnostic.message = "WAL record checksum mismatch";
    diagnostic.rawLine =
        "AKVWAL2 1 set 757365726e616d65 616c6578 00000000";

    const std::string formatted =
        AsterKV::Wal::formatWalRecoveryDiagnostic(diagnostic);

    return formatted.find("WAL recovery failed") != std::string::npos &&
           formatted.find("kind=record_parse_failed") != std::string::npos &&
           formatted.find("path=/tmp/asterkv.wal") != std::string::npos &&
           formatted.find("line=7") != std::string::npos &&
           formatted.find("checksum mismatch") != std::string::npos &&
           formatted.find("raw=\"AKVWAL2") != std::string::npos;
}

[[nodiscard]] bool testFormatsReplayDiagnostic() {
    AsterKV::Wal::WalRecoveryDiagnostic diagnostic;
    diagnostic.kind =
        AsterKV::Wal::WalRecoveryFailureKind::RecordReplayFailed;
    diagnostic.sequenceNumber = 11;
    diagnostic.message = "key not found";

    const std::string formatted =
        AsterKV::Wal::formatWalRecoveryDiagnostic(diagnostic);

    return formatted.find("kind=record_replay_failed") != std::string::npos &&
           formatted.find("sequence=11") != std::string::npos &&
           formatted.find("key not found") != std::string::npos;
}

    [[nodiscard]] bool testFormatsSequenceDiagnostic() {
    AsterKV::Wal::WalRecoveryDiagnostic diagnostic;
    diagnostic.kind = AsterKV::Wal::WalRecoveryFailureKind::SequenceGap;
    diagnostic.filePath = "/tmp/asterkv.wal";
    diagnostic.lineNumber = 2;
    diagnostic.sequenceNumber = 3;
    diagnostic.message = "WAL sequence gap";

    const std::string formatted =
        AsterKV::Wal::formatWalRecoveryDiagnostic(diagnostic);

    return formatted.find("kind=sequence_gap") != std::string::npos &&
           formatted.find("path=/tmp/asterkv.wal") != std::string::npos &&
           formatted.find("line=2") != std::string::npos &&
           formatted.find("sequence=3") != std::string::npos &&
           formatted.find("WAL sequence gap") != std::string::npos;
}

[[nodiscard]] bool testDiagnosticStatusUsesInvalidArgumentForParseFailure() {
    AsterKV::Wal::WalRecoveryDiagnostic diagnostic;
    diagnostic.kind =
        AsterKV::Wal::WalRecoveryFailureKind::RecordParseFailed;
    diagnostic.lineNumber = 1;
    diagnostic.message = "bad record";

    const AsterKV::Core::Status status =
        AsterKV::Wal::makeWalRecoveryDiagnosticStatus(diagnostic);

    return !status.isOk() &&
           status.code() == AsterKV::Core::ErrorCode::InvalidArgument &&
           status.message().find("kind=record_parse_failed") !=
               std::string::npos;
}

[[nodiscard]] bool testDiagnosticStatusUsesUnavailableForOpenFailure() {
    AsterKV::Wal::WalRecoveryDiagnostic diagnostic;
    diagnostic.kind = AsterKV::Wal::WalRecoveryFailureKind::OpenFailed;
    diagnostic.filePath = "/tmp/missing.wal";
    diagnostic.message = "failed to open WAL file for read";

    const AsterKV::Core::Status status =
        AsterKV::Wal::makeWalRecoveryDiagnosticStatus(diagnostic);

    return !status.isOk() &&
           status.code() == AsterKV::Core::ErrorCode::Unavailable &&
           status.message().find("kind=open_failed") != std::string::npos;
}

[[nodiscard]] bool runTest(const char* name, bool (*test)()) {
    if (test()) {
        return true;
    }

    std::cerr << "FAILED: " << name << '\n';
    return false;
}

} // namespace

int main() {
    if (!runTest("testPolicyToString", testPolicyToString)) {
        return 1;
    }

    if (!runTest("testParsesPolicy", testParsesPolicy)) {
        return 1;
    }

    if (!runTest("testRejectsUnknownPolicy", testRejectsUnknownPolicy)) {
        return 1;
    }

    if (!runTest("testFailureKindToString", testFailureKindToString)) {
        return 1;
    }

    if (!runTest("testFormatsLineDiagnostic", testFormatsLineDiagnostic)) {
        return 1;
    }

    if (!runTest("testFormatsSequenceDiagnostic", testFormatsSequenceDiagnostic)) {
        return 1;
    }

    if (!runTest("testFormatsReplayDiagnostic", testFormatsReplayDiagnostic)) {
        return 1;
    }

    if (!runTest(
            "testDiagnosticStatusUsesInvalidArgumentForParseFailure",
            testDiagnosticStatusUsesInvalidArgumentForParseFailure)) {
        return 1;
    }

    if (!runTest(
            "testDiagnosticStatusUsesUnavailableForOpenFailure",
            testDiagnosticStatusUsesUnavailableForOpenFailure)) {
        return 1;
    }

    return 0;
}
