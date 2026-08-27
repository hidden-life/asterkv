#include <asterkv/snapshot/snapshot_record.h>

#include <iostream>

namespace {

[[nodiscard]] bool testSnapshotRecordTypeToString() {
    return AsterKV::Snapshot::snapshotRecordTypeToString(
               AsterKV::Snapshot::SnapshotRecordType::Header) == "header" &&
           AsterKV::Snapshot::snapshotRecordTypeToString(
               AsterKV::Snapshot::SnapshotRecordType::Entry) == "entry";
}

[[nodiscard]] bool testParsesSnapshotRecordType() {
    const auto header =
        AsterKV::Snapshot::snapshotRecordTypeFromString("header");
    const auto entry =
        AsterKV::Snapshot::snapshotRecordTypeFromString("entry");

    return header.isOk() &&
           header.value() ==
               AsterKV::Snapshot::SnapshotRecordType::Header &&
           entry.isOk() &&
           entry.value() ==
               AsterKV::Snapshot::SnapshotRecordType::Entry;
}

[[nodiscard]] bool testRejectsUnknownSnapshotRecordType() {
    return AsterKV::Snapshot::snapshotRecordTypeFromString("metadata")
        .isError();
}

[[nodiscard]] bool testMakesHeaderRecord() {
    const AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotHeaderRecord(3, 2);

    return record.type == AsterKV::Snapshot::SnapshotRecordType::Header &&
           record.lastWalSequenceNumber == 3 &&
           record.entryCount == 2 &&
           record.key.empty() &&
           record.value.empty();
}

[[nodiscard]] bool testMakesEntryRecord() {
    const AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotEntryRecord("username", "alex");

    return record.type == AsterKV::Snapshot::SnapshotRecordType::Entry &&
           record.lastWalSequenceNumber == 0 &&
           record.entryCount == 0 &&
           record.key == "username" &&
           record.value == "alex";
}

[[nodiscard]] bool testValidatesHeaderRecord() {
    const AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotHeaderRecord(3, 2);

    return AsterKV::Snapshot::validateRecord(record).isOk();
}

[[nodiscard]] bool testValidatesEntryRecord() {
    const AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotEntryRecord("username", "alex");

    return AsterKV::Snapshot::validateRecord(record).isOk();
}

[[nodiscard]] bool testRejectsHeaderWithKey() {
    AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotHeaderRecord(3, 2);
    record.key = "username";

    return !AsterKV::Snapshot::validateRecord(record).isOk();
}

[[nodiscard]] bool testRejectsEntryWithHeaderMetadata() {
    AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotEntryRecord("username", "alex");
    record.lastWalSequenceNumber = 3;

    return !AsterKV::Snapshot::validateRecord(record).isOk();
}

[[nodiscard]] bool testRejectsEntryWithEmptyKey() {
    const AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotEntryRecord("", "alex");

    return !AsterKV::Snapshot::validateRecord(record).isOk();
}

[[nodiscard]] bool testRejectsEntryWithEmptyValue() {
    const AsterKV::Snapshot::SnapshotRecord record =
        AsterKV::Snapshot::makeSnapshotEntryRecord("username", "");

    return !AsterKV::Snapshot::validateRecord(record).isOk();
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
    if (!runTest("testSnapshotRecordTypeToString", testSnapshotRecordTypeToString)) {
        return 1;
    }

    if (!runTest("testParsesSnapshotRecordType", testParsesSnapshotRecordType)) {
        return 1;
    }

    if (!runTest("testRejectsUnknownSnapshotRecordType", testRejectsUnknownSnapshotRecordType)) {
        return 1;
    }

    if (!runTest("testMakesHeaderRecord", testMakesHeaderRecord)) {
        return 1;
    }

    if (!runTest("testMakesEntryRecord", testMakesEntryRecord)) {
        return 1;
    }

    if (!runTest("testValidatesHeaderRecord", testValidatesHeaderRecord)) {
        return 1;
    }

    if (!runTest("testValidatesEntryRecord", testValidatesEntryRecord)) {
        return 1;
    }

    if (!runTest("testRejectsHeaderWithKey", testRejectsHeaderWithKey)) {
        return 1;
    }

    if (!runTest("testRejectsEntryWithHeaderMetadata", testRejectsEntryWithHeaderMetadata)) {
        return 1;
    }

    if (!runTest("testRejectsEntryWithEmptyKey", testRejectsEntryWithEmptyKey)) {
        return 1;
    }

    if (!runTest("testRejectsEntryWithEmptyValue", testRejectsEntryWithEmptyValue)) {
        return 1;
    }

    return 0;
}
