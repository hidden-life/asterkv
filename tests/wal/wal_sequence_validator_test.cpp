#include <asterkv/wal/wal_sequence_validator.h>

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

[[nodiscard]] bool contains(
    std::string_view value,
    std::string_view expectedPart) {
    return value.find(expectedPart) != std::string_view::npos;
}

[[nodiscard]] bool testAcceptsEmptyRecords() {
    const std::vector<AsterKV::Wal::WalRecord> records;

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(records);

    return status.isOk();
}

[[nodiscard]] bool testAcceptsSingleRecordStartingAtOne() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(records);

    return status.isOk();
}

[[nodiscard]] bool testAcceptsStrictlyIncreasingSequence() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
        AsterKV::Wal::makeSetRecord(2, "role", "admin"),
        AsterKV::Wal::makeDelRecord(3, "username"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(records);

    return status.isOk();
}

[[nodiscard]] bool testAcceptsCustomExpectedFirstSequence() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(10, "username", "alex"),
        AsterKV::Wal::makeSetRecord(11, "role", "admin"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(
            records,
            {},
            AsterKV::Wal::WalSequenceValidationOptions{
                .expectedFirstSequenceNumber = 10,
            });

    return status.isOk();
}

[[nodiscard]] bool testRejectsInvalidExpectedFirstSequence() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(
            records,
            {},
            AsterKV::Wal::WalSequenceValidationOptions{
                .expectedFirstSequenceNumber = 0,
            });

    return !status.isOk();
}

[[nodiscard]] bool testRejectsFirstSequenceGap() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(2, "username", "alex"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(
            records,
            "/tmp/asterkv.wal");

    return !status.isOk() &&
           contains(status.message(), "kind=sequence_gap") &&
           contains(status.message(), "path=/tmp/asterkv.wal") &&
           contains(status.message(), "line=1") &&
           contains(status.message(), "sequence=2");
}

[[nodiscard]] bool testRejectsMiddleSequenceGap() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
        AsterKV::Wal::makeSetRecord(3, "role", "admin"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(records);

    return !status.isOk() &&
           contains(status.message(), "kind=sequence_gap") &&
           contains(status.message(), "line=2") &&
           contains(status.message(), "sequence=3");
}

[[nodiscard]] bool testRejectsDuplicateSequence() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
        AsterKV::Wal::makeSetRecord(1, "role", "admin"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(records);

    return !status.isOk() &&
           contains(status.message(), "kind=duplicate_sequence") &&
           contains(status.message(), "line=2") &&
           contains(status.message(), "sequence=1");
}

[[nodiscard]] bool testRejectsOutOfOrderSequence() {
    const std::vector<AsterKV::Wal::WalRecord> records{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
        AsterKV::Wal::makeSetRecord(2, "role", "admin"),
        AsterKV::Wal::makeDelRecord(1, "username"),
    };

    const AsterKV::Core::Status status =
        AsterKV::Wal::validateWalSequenceOrder(records);

    return !status.isOk() &&
           contains(status.message(), "kind=sequence_out_of_order") &&
           contains(status.message(), "line=3") &&
           contains(status.message(), "sequence=1");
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
    if (!runTest("testAcceptsEmptyRecords", testAcceptsEmptyRecords)) {
        return 1;
    }

    if (!runTest(
            "testAcceptsSingleRecordStartingAtOne",
            testAcceptsSingleRecordStartingAtOne)) {
        return 1;
    }

    if (!runTest(
            "testAcceptsStrictlyIncreasingSequence",
            testAcceptsStrictlyIncreasingSequence)) {
        return 1;
    }

    if (!runTest(
            "testAcceptsCustomExpectedFirstSequence",
            testAcceptsCustomExpectedFirstSequence)) {
        return 1;
    }

    if (!runTest(
            "testRejectsInvalidExpectedFirstSequence",
            testRejectsInvalidExpectedFirstSequence)) {
        return 1;
    }

    if (!runTest("testRejectsFirstSequenceGap", testRejectsFirstSequenceGap)) {
        return 1;
    }

    if (!runTest(
            "testRejectsMiddleSequenceGap",
            testRejectsMiddleSequenceGap)) {
        return 1;
    }

    if (!runTest(
            "testRejectsDuplicateSequence",
            testRejectsDuplicateSequence)) {
        return 1;
    }

    if (!runTest(
            "testRejectsOutOfOrderSequence",
            testRejectsOutOfOrderSequence)) {
        return 1;
    }

    return 0;
}
