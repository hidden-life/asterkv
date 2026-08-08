#include <asterkv/wal/wal_record_codec.h>

#include <iostream>
#include <string>

namespace {

[[nodiscard]] bool testSerializesSetRecordAsCurrentV2() {
    const AsterKV::Wal::WalRecord record =
        AsterKV::Wal::makeSetRecord(1, "username", "alex");

    const auto serialized = AsterKV::Wal::serialize(record);

    return serialized.isOk() &&
           serialized.value() ==
               "AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1\n";
}

[[nodiscard]] bool testSerializesDelRecordAsCurrentV2() {
    const AsterKV::Wal::WalRecord record =
        AsterKV::Wal::makeDelRecord(2, "username");

    const auto serialized = AsterKV::Wal::serialize(record);

    return serialized.isOk() &&
           serialized.value() ==
               "AKVWAL2 2 del 757365726e616d65 - a3b2516f\n";
}

[[nodiscard]] bool testDeserializesCurrentV2SetRecord() {
    const auto record = AsterKV::Wal::deserialize(
        "AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1\n");

    return record.isOk() &&
           record.value().sequenceNumber == 1 &&
           record.value().type == AsterKV::Wal::WalRecordType::Set &&
           record.value().key == "username" &&
           record.value().value == "alex";
}

[[nodiscard]] bool testDeserializesCurrentV2DelRecord() {
    const auto record = AsterKV::Wal::deserialize(
        "AKVWAL2 2 del 757365726e616d65 - a3b2516f\n");

    return record.isOk() &&
           record.value().sequenceNumber == 2 &&
           record.value().type == AsterKV::Wal::WalRecordType::Del &&
           record.value().key == "username" &&
           record.value().value.empty();
}

[[nodiscard]] bool testDeserializesCurrentV2CrLfRecord() {
    const auto record = AsterKV::Wal::deserialize(
        "AKVWAL2 3 set 6b6579 76616c7565 8619c517\r\n");

    return record.isOk() &&
           record.value().sequenceNumber == 3 &&
           record.value().type == AsterKV::Wal::WalRecordType::Set &&
           record.value().key == "key" &&
           record.value().value == "value";
}

[[nodiscard]] bool testDeserializesLegacyV1SetRecord() {
    const auto record = AsterKV::Wal::deserialize(
        "AKVWAL1 1 set 757365726e616d65 616c6578\n");

    return record.isOk() &&
           record.value().sequenceNumber == 1 &&
           record.value().type == AsterKV::Wal::WalRecordType::Set &&
           record.value().key == "username" &&
           record.value().value == "alex";
}

[[nodiscard]] bool testDeserializesLegacyV1DelRecord() {
    const auto record = AsterKV::Wal::deserialize(
        "AKVWAL1 2 del 757365726e616d65 -\n");

    return record.isOk() &&
           record.value().sequenceNumber == 2 &&
           record.value().type == AsterKV::Wal::WalRecordType::Del &&
           record.value().key == "username" &&
           record.value().value.empty();
}

[[nodiscard]] bool testRoundTripsRecordWithSpaces() {
    const AsterKV::Wal::WalRecord original =
        AsterKV::Wal::makeSetRecord(4, "user name", "hello alex");

    const auto serialized = AsterKV::Wal::serialize(original);

    if (serialized.isError()) {
        return false;
    }

    const auto restored = AsterKV::Wal::deserialize(serialized.value());

    return restored.isOk() &&
           restored.value().sequenceNumber == original.sequenceNumber &&
           restored.value().type == original.type &&
           restored.value().key == original.key &&
           restored.value().value == original.value;
}

[[nodiscard]] bool testRoundTripsRecordWithSymbols() {
    const AsterKV::Wal::WalRecord original =
        AsterKV::Wal::makeSetRecord(5, "user:name", "value=one/two");

    const auto serialized = AsterKV::Wal::serialize(original);

    if (serialized.isError()) {
        return false;
    }

    const auto restored = AsterKV::Wal::deserialize(serialized.value());

    return restored.isOk() &&
           restored.value().sequenceNumber == original.sequenceNumber &&
           restored.value().type == original.type &&
           restored.value().key == original.key &&
           restored.value().value == original.value;
}

[[nodiscard]] bool testRejectsInvalidRecordForSerialization() {
    const AsterKV::Wal::WalRecord invalidRecord =
        AsterKV::Wal::makeSetRecord(0, "username", "alex");

    return AsterKV::Wal::serialize(invalidRecord).isError();
}

[[nodiscard]] bool testRejectsEmptySerializedRecord() {
    return AsterKV::Wal::deserialize("").isError();
}

[[nodiscard]] bool testRejectsUnsupportedVersion() {
    return AsterKV::Wal::deserialize(
        "BADWAL1 1 set 6b6579 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsLegacyV1InvalidFieldCount() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 set 6b6579\n").isError();
}

[[nodiscard]] bool testRejectsCurrentV2InvalidFieldCount() {
    return AsterKV::Wal::deserialize(
        "AKVWAL2 1 set 6b6579 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsLegacyV1ExtraChecksumField() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 set 6b6579 76616c7565 6b8f16fe\n").isError();
}

[[nodiscard]] bool testRejectsEmptyFieldFromDoubleSpace() {
    return AsterKV::Wal::deserialize(
        "AKVWAL2 1  set 6b6579 76616c7565 6b8f16fe\n").isError();
}

[[nodiscard]] bool testRejectsChecksumMismatch() {
    return AsterKV::Wal::deserialize(
        "AKVWAL2 1 set 757365726e616d65 616c6578 00000000\n").isError();
}

[[nodiscard]] bool testRejectsInvalidChecksumHex() {
    return AsterKV::Wal::deserialize(
        "AKVWAL2 1 set 757365726e616d65 616c6578 zzzzzzzz\n").isError();
}

[[nodiscard]] bool testRejectsInvalidSequenceNumber() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 nope set 6b6579 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsZeroSequenceNumber() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 0 set 6b6579 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsUnknownType() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 put 6b6579 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsOddHexLength() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 set 6b657 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsInvalidHexDigit() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 set 6b6579 zz\n").isError();
}

[[nodiscard]] bool testRejectsEmptyKey() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 set - 76616c7565\n").isError();
}

[[nodiscard]] bool testRejectsSetWithEmptyValue() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 set 6b6579 -\n").isError();
}

[[nodiscard]] bool testRejectsDelWithValue() {
    return AsterKV::Wal::deserialize(
        "AKVWAL1 1 del 6b6579 76616c7565\n").isError();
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
    if (!runTest("testSerializesSetRecordAsCurrentV2", testSerializesSetRecordAsCurrentV2)) {
        return 1;
    }

    if (!runTest("testSerializesDelRecordAsCurrentV2", testSerializesDelRecordAsCurrentV2)) {
        return 1;
    }

    if (!runTest("testDeserializesCurrentV2SetRecord", testDeserializesCurrentV2SetRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesCurrentV2DelRecord", testDeserializesCurrentV2DelRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesCurrentV2CrLfRecord", testDeserializesCurrentV2CrLfRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesLegacyV1SetRecord", testDeserializesLegacyV1SetRecord)) {
        return 1;
    }

    if (!runTest("testDeserializesLegacyV1DelRecord", testDeserializesLegacyV1DelRecord)) {
        return 1;
    }

    if (!runTest("testRoundTripsRecordWithSpaces", testRoundTripsRecordWithSpaces)) {
        return 1;
    }

    if (!runTest("testRoundTripsRecordWithSymbols", testRoundTripsRecordWithSymbols)) {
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

    if (!runTest("testRejectsLegacyV1InvalidFieldCount", testRejectsLegacyV1InvalidFieldCount)) {
        return 1;
    }

    if (!runTest("testRejectsCurrentV2InvalidFieldCount", testRejectsCurrentV2InvalidFieldCount)) {
        return 1;
    }

    if (!runTest("testRejectsLegacyV1ExtraChecksumField", testRejectsLegacyV1ExtraChecksumField)) {
        return 1;
    }

    if (!runTest("testRejectsEmptyFieldFromDoubleSpace", testRejectsEmptyFieldFromDoubleSpace)) {
        return 1;
    }

    if (!runTest("testRejectsChecksumMismatch", testRejectsChecksumMismatch)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidChecksumHex", testRejectsInvalidChecksumHex)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidSequenceNumber", testRejectsInvalidSequenceNumber)) {
        return 1;
    }

    if (!runTest("testRejectsZeroSequenceNumber", testRejectsZeroSequenceNumber)) {
        return 1;
    }

    if (!runTest("testRejectsUnknownType", testRejectsUnknownType)) {
        return 1;
    }

    if (!runTest("testRejectsOddHexLength", testRejectsOddHexLength)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidHexDigit", testRejectsInvalidHexDigit)) {
        return 1;
    }

    if (!runTest("testRejectsEmptyKey", testRejectsEmptyKey)) {
        return 1;
    }

    if (!runTest("testRejectsSetWithEmptyValue", testRejectsSetWithEmptyValue)) {
        return 1;
    }

    if (!runTest("testRejectsDelWithValue", testRejectsDelWithValue)) {
        return 1;
    }

    return 0;
}
