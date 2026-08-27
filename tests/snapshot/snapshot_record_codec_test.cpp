#include <asterkv/snapshot/snapshot_record_codec.h>
#include <string>
#include <string_view>
#include <iostream>

namespace {


[[nodiscard]] bool expectEqual(
        std::string_view actual,
        std::string_view expected) {
        if (actual == expected) {
            return true;
        }

        std::cerr << "EXPECTED: [" << expected << "]\n";
        std::cerr << "ACTUAL:   [" << actual << "]\n";

        return false;
    }

[[nodiscard]] bool testSerializesHeaderRecord() {
    const auto serialized =
        AsterKV::Snapshot::serialize(
            AsterKV::Snapshot::makeSnapshotHeaderRecord(3, 2));

    return serialized.isOk() &&
           serialized.value() ==
               "AKVSNAP1 header 3 2 54918c59\n";
}

[[nodiscard]] bool testSerializesEmptyHeaderRecord() {
    const auto serialized =
        AsterKV::Snapshot::serialize(
            AsterKV::Snapshot::makeSnapshotHeaderRecord(0, 0));

    return serialized.isOk() &&
           serialized.value() ==
               "AKVSNAP1 header 0 0 b8d9532c\n";
}

[[nodiscard]] bool testSerializesEntryRecord() {
    const auto serialized =
        AsterKV::Snapshot::serialize(
            AsterKV::Snapshot::makeSnapshotEntryRecord(
                "username",
                "alex"));

    if (serialized.isError()) {
        std::cerr << "SERIALIZE ERROR: "
                  << serialized.status().message()
                  << '\n';

        return false;
    }

    return expectEqual(
        serialized.value(),
        "AKVSNAP1 entry 757365726e616d65 616c6578 d60bdeef\n");
}

[[nodiscard]] bool testSerializesSecondEntryRecord() {
    const auto serialized =
        AsterKV::Snapshot::serialize(
            AsterKV::Snapshot::makeSnapshotEntryRecord(
                "role",
                "admin"));

    if (serialized.isError()) {
        std::cerr << "SERIALIZE ERROR: "
                  << serialized.status().message()
                  << '\n';

        return false;
    }

    return expectEqual(
        serialized.value(),
        "AKVSNAP1 entry 726f6c65 61646d696e b49cecb0\n");
}

[[nodiscard]] bool testDeserializesHeaderRecord() {
    const auto record =
        AsterKV::Snapshot::deserialize(
            "AKVSNAP1 header 3 2 54918c59\n");

    return record.isOk() &&
           record.value().type ==
               AsterKV::Snapshot::SnapshotRecordType::Header &&
           record.value().lastWalSequenceNumber == 3 &&
           record.value().entryCount == 2 &&
           record.value().key.empty() &&
           record.value().value.empty();
}

[[nodiscard]] bool testDeserializesEntryRecord() {
    const auto record =
        AsterKV::Snapshot::deserialize(
            "AKVSNAP1 entry 757365726e616d65 616c6578 d60bdeef\n");

    return record.isOk() &&
           record.value().type ==
               AsterKV::Snapshot::SnapshotRecordType::Entry &&
           record.value().lastWalSequenceNumber == 0 &&
           record.value().entryCount == 0 &&
           record.value().key == "username" &&
           record.value().value == "alex";
}

[[nodiscard]] bool testDeserializesCrLfEntryRecord() {
    const auto record =
        AsterKV::Snapshot::deserialize(
            "AKVSNAP1 entry 6b6579 76616c7565 31d96c87\r\n");

    return record.isOk() &&
           record.value().type ==
               AsterKV::Snapshot::SnapshotRecordType::Entry &&
           record.value().key == "key" &&
           record.value().value == "value";
}

[[nodiscard]] bool testRoundTripsHeaderRecord() {
    const AsterKV::Snapshot::SnapshotRecord original =
        AsterKV::Snapshot::makeSnapshotHeaderRecord(5, 2);

    const auto serialized = AsterKV::Snapshot::serialize(original);

    if (serialized.isError()) {
        return false;
    }

    const auto restored =
        AsterKV::Snapshot::deserialize(serialized.value());

    return restored.isOk() &&
           restored.value().type == original.type &&
           restored.value().lastWalSequenceNumber ==
               original.lastWalSequenceNumber &&
           restored.value().entryCount == original.entryCount;
}

[[nodiscard]] bool testRoundTripsEntryWithSpaces() {
    const AsterKV::Snapshot::SnapshotRecord original =
        AsterKV::Snapshot::makeSnapshotEntryRecord(
            "user name",
            "hello alex");

    const auto serialized = AsterKV::Snapshot::serialize(original);

    if (serialized.isError()) {
        return false;
    }

    const auto restored =
        AsterKV::Snapshot::deserialize(serialized.value());

    return restored.isOk() &&
           restored.value().type == original.type &&
           restored.value().key == original.key &&
           restored.value().value == original.value;
}

[[nodiscard]] bool testRoundTripsEntryWithSymbols() {
    const AsterKV::Snapshot::SnapshotRecord original =
        AsterKV::Snapshot::makeSnapshotEntryRecord(
            "user:name",
            "value=one/two");

    const auto serialized = AsterKV::Snapshot::serialize(original);

    if (serialized.isError()) {
        return false;
    }

    const auto restored =
        AsterKV::Snapshot::deserialize(serialized.value());

    return restored.isOk() &&
           restored.value().type == original.type &&
           restored.value().key == original.key &&
           restored.value().value == original.value;
}

[[nodiscard]] bool testRejectsInvalidRecordForSerialization() {
    const AsterKV::Snapshot::SnapshotRecord invalidRecord =
        AsterKV::Snapshot::makeSnapshotEntryRecord("", "alex");

    return AsterKV::Snapshot::serialize(invalidRecord).isError();
}

[[nodiscard]] bool testRejectsEmptySerializedRecord() {
    return AsterKV::Snapshot::deserialize("").isError();
}

[[nodiscard]] bool testRejectsUnsupportedVersion() {
    return AsterKV::Snapshot::deserialize(
        "BADSNAP1 header 3 2 54918c59\n").isError();
}

[[nodiscard]] bool testRejectsUnknownType() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 metadata 3 2 54918c59\n").isError();
}

[[nodiscard]] bool testRejectsHeaderInvalidFieldCount() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 header 3 2\n").isError();
}

[[nodiscard]] bool testRejectsEntryInvalidFieldCount() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 entry 757365726e616d65 616c6578\n").isError();
}

[[nodiscard]] bool testRejectsEmptyFieldFromDoubleSpace() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 entry 757365726e616d65  616c6578 d60bdeef\n").isError();
}

[[nodiscard]] bool testRejectsInvalidHeaderNumber() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 header nope 2 54918c59\n").isError();
}

[[nodiscard]] bool testRejectsInvalidEntryCount() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 header 3 nope 54918c59\n").isError();
}

[[nodiscard]] bool testRejectsChecksumMismatch() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 entry 757365726e616d65 616c6578 00000000\n").isError();
}

[[nodiscard]] bool testRejectsInvalidChecksumHex() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 entry 757365726e616d65 616c6578 zzzzzzzz\n").isError();
}

[[nodiscard]] bool testRejectsOddHexLength() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 entry 757365726e616d6 616c6578 d60bdeef\n").isError();
}

[[nodiscard]] bool testRejectsInvalidHexDigit() {
    return AsterKV::Snapshot::deserialize(
        "AKVSNAP1 entry zz 616c6578 d60bdeef\n").isError();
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
    if (!runTest("testSerializesHeaderRecord", testSerializesHeaderRecord)) {
        return 1;
    }

    if (!runTest("testSerializesEmptyHeaderRecord", testSerializesEmptyHeaderRecord)) {
        return 1;
    }

    if (!runTest("testSerializesEntryRecord", testSerializesEntryRecord)) {
        return 1;
    }

    if (!runTest("testSerializesSecondEntryRecord", testSerializesSecondEntryRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesHeaderRecord", testDeserializesHeaderRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesEntryRecord", testDeserializesEntryRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesCrLfEntryRecord", testDeserializesCrLfEntryRecord)) {
        return 1;
    }

    if (!runTest("testRoundTripsHeaderRecord", testRoundTripsHeaderRecord)) {
        return 1;
    }

    if (!runTest("testRoundTripsEntryWithSpaces", testRoundTripsEntryWithSpaces)) {
        return 1;
    }

    if (!runTest("testRoundTripsEntryWithSymbols", testRoundTripsEntryWithSymbols)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidRecordForSerialization", testRejectsInvalidRecordForSerialization)) {
        return 1;
    }

    if (!runTest("testRejectsEmptySerializedRecord", testRejectsEmptySerializedRecord)) {
        return 1;
    }

    if (!runTest("testRejectsUnsupportedVersion", testRejectsUnsupportedVersion)) {
        return 1;
    }

    if (!runTest("testRejectsUnknownType", testRejectsUnknownType)) {
        return 1;
    }

    if (!runTest("testRejectsHeaderInvalidFieldCount", testRejectsHeaderInvalidFieldCount)) {
        return 1;
    }

    if (!runTest("testRejectsEntryInvalidFieldCount", testRejectsEntryInvalidFieldCount)) {
        return 1;
    }

    if (!runTest("testRejectsEmptyFieldFromDoubleSpace", testRejectsEmptyFieldFromDoubleSpace)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidHeaderNumber", testRejectsInvalidHeaderNumber)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidEntryCount", testRejectsInvalidEntryCount)) {
        return 1;
    }

    if (!runTest("testRejectsChecksumMismatch", testRejectsChecksumMismatch)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidChecksumHex", testRejectsInvalidChecksumHex)) {
        return 1;
    }

    if (!runTest("testRejectsOddHexLength", testRejectsOddHexLength)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidHexDigit", testRejectsInvalidHexDigit)) {
        return 1;
    }

    return 0;
}
