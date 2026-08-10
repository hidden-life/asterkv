#include <asterkv/wal/wal_file_reader.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <iostream>

namespace {

[[nodiscard]] std::filesystem::path makeTempWalPath(std::string_view suffix) {
    const auto now = std::chrono::steady_clock::now()
                         .time_since_epoch()
                         .count();

    std::string fileName = "asterkv_wal_reader_test_";
    fileName.append(std::to_string(now));
    fileName.push_back('_');
    fileName.append(suffix);
    fileName.append(".wal");

    return std::filesystem::temp_directory_path() / fileName;
}

    [[nodiscard]] bool contains(
    std::string_view value,
    std::string_view expectedPart) {
    return value.find(expectedPart) != std::string_view::npos;
}

void writeFile(const std::filesystem::path& path, std::string_view content) {
    std::ofstream output{path, std::ios::binary};
    output << content;
}

void removeIfExists(const std::filesystem::path& path) {
    std::error_code error;
    std::filesystem::remove(path, error);
}

[[nodiscard]] bool testReadsEmptyFile() {
    const std::filesystem::path path = makeTempWalPath("empty");
    removeIfExists(path);
    writeFile(path, "");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isOk() && records.value().empty();
}

[[nodiscard]] bool testReadsSingleSetRecord() {
    const std::filesystem::path path = makeTempWalPath("single_set");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL1 1 set 757365726e616d65 616c6578\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isOk() &&
           records.value().size() == 1 &&
           records.value()[0].sequenceNumber == 1 &&
           records.value()[0].type == AsterKV::Wal::WalRecordType::Set &&
           records.value()[0].key == "username" &&
           records.value()[0].value == "alex";
}

[[nodiscard]] bool testReadsMultipleRecordsInOrder() {
    const std::filesystem::path path = makeTempWalPath("multiple");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL1 1 set 757365726e616d65 616c6578\n"
        "AKVWAL1 2 del 757365726e616d65 -\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isOk() &&
           records.value().size() == 2 &&
           records.value()[0].sequenceNumber == 1 &&
           records.value()[0].type == AsterKV::Wal::WalRecordType::Set &&
           records.value()[0].key == "username" &&
           records.value()[0].value == "alex" &&
           records.value()[1].sequenceNumber == 2 &&
           records.value()[1].type == AsterKV::Wal::WalRecordType::Del &&
           records.value()[1].key == "username" &&
           records.value()[1].value.empty();
}

[[nodiscard]] bool testReadsCrLfRecords() {
    const std::filesystem::path path = makeTempWalPath("crlf");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL1 1 set 6b6579 76616c7565\r\n"
        "AKVWAL1 2 del 6b6579 -\r\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isOk() &&
           records.value().size() == 2 &&
           records.value()[0].key == "key" &&
           records.value()[0].value == "value" &&
           records.value()[1].key == "key" &&
           records.value()[1].value.empty();
}

[[nodiscard]] bool testReaderClassReadsRecords() {
    const std::filesystem::path path = makeTempWalPath("reader_class");
    removeIfExists(path);

    writeFile(path, "AKVWAL1 1 set 6b6579 76616c7565\n");

    const AsterKV::Wal::WalFileReader reader{path.string()};
    const auto records = reader.readAll();

    removeIfExists(path);

    return reader.path() == path.string() &&
           records.isOk() &&
           records.value().size() == 1 &&
           records.value()[0].key == "key" &&
           records.value()[0].value == "value";
}

[[nodiscard]] bool testRejectsEmptyPath() {
    const auto records = AsterKV::Wal::readRecordsFromFile("");

    return records.isError();
}

    [[nodiscard]] bool testRejectsMissingFile() {
        const std::filesystem::path path = makeTempWalPath("missing");
        removeIfExists(path);

        const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

        return records.isError() &&
               contains(records.status().message(), "kind=open_failed") &&
               contains(records.status().message(), path.string());
    }

    [[nodiscard]] bool testRejectsInvalidRecordLine() {
        const std::filesystem::path path = makeTempWalPath("invalid_record");
        removeIfExists(path);

        writeFile(path, "BADWAL1 1 set 6b6579 76616c7565\n");

        const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

        removeIfExists(path);

        return records.isError() &&
               contains(records.status().message(), "kind=record_parse_failed") &&
               contains(records.status().message(), "line=1") &&
               contains(records.status().message(), "BADWAL1");
    }

    [[nodiscard]] bool testRejectsEmptyRecordLine() {
        const std::filesystem::path path = makeTempWalPath("empty_line");
        removeIfExists(path);

        writeFile(
            path,
            "AKVWAL1 1 set 6b6579 76616c7565\n"
            "\n");

        const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

        removeIfExists(path);

        return records.isError() &&
               contains(records.status().message(), "kind=empty_record_line") &&
               contains(records.status().message(), "line=2");
    }

    [[nodiscard]] bool testRejectsSecondInvalidRecordLine() {
        const std::filesystem::path path = makeTempWalPath("second_invalid");
        removeIfExists(path);

        writeFile(
            path,
            "AKVWAL1 1 set 6b6579 76616c7565\n"
            "AKVWAL1 0 set 6b6579 76616c7565\n");

        const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

        removeIfExists(path);

        return records.isError() &&
               contains(records.status().message(), "kind=record_parse_failed") &&
               contains(records.status().message(), "line=2");
    }

    [[nodiscard]] bool testRejectsChecksumMismatchWithDiagnostic() {
    const std::filesystem::path path = makeTempWalPath("checksum_mismatch");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL2 1 set 757365726e616d65 616c6578 00000000\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isError() &&
           contains(records.status().message(), "kind=record_parse_failed") &&
           contains(records.status().message(), "line=1") &&
           contains(records.status().message(), "checksum mismatch") &&
           contains(records.status().message(), "AKVWAL2");
}

    [[nodiscard]] bool testRejectsDuplicateSequenceWithDiagnostic() {
    const std::filesystem::path path = makeTempWalPath("duplicate_sequence");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1\n"
        "AKVWAL2 1 set 726f6c65 61646d696e fab1ec7b\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isError() &&
           contains(records.status().message(), "kind=duplicate_sequence") &&
           contains(records.status().message(), "line=2") &&
           contains(records.status().message(), "sequence=1");
}

[[nodiscard]] bool testRejectsSequenceGapWithDiagnostic() {
    const std::filesystem::path path = makeTempWalPath("sequence_gap");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1\n"
        "AKVWAL2 3 del 757365726e616d65 - 22973448\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isError() &&
           contains(records.status().message(), "kind=sequence_gap") &&
           contains(records.status().message(), "line=2") &&
           contains(records.status().message(), "sequence=3");
}

    [[nodiscard]] bool testRejectsOutOfOrderSequenceWithDiagnostic() {
    const std::filesystem::path path = makeTempWalPath("sequence_out_of_order");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1\n"
        "AKVWAL2 2 set 726f6c65 61646d696e cf5c5a28\n"
        "AKVWAL2 1 del 757365726e616d65 - fbacf847\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isError() &&
           contains(records.status().message(), "kind=sequence_out_of_order") &&
           contains(records.status().message(), "line=3") &&
           contains(records.status().message(), "sequence=1");
}

    [[nodiscard]] bool testReadsCurrentV2Records() {
    const std::filesystem::path path = makeTempWalPath("v2");
    removeIfExists(path);

    writeFile(
        path,
        "AKVWAL2 1 set 757365726e616d65 616c6578 8578e7b1\n"
        "AKVWAL2 2 del 757365726e616d65 - a3b2516f\n");

    const auto records = AsterKV::Wal::readRecordsFromFile(path.string());

    removeIfExists(path);

    return records.isOk() &&
           records.value().size() == 2 &&
           records.value()[0].sequenceNumber == 1 &&
           records.value()[0].type == AsterKV::Wal::WalRecordType::Set &&
           records.value()[0].key == "username" &&
           records.value()[0].value == "alex" &&
           records.value()[1].sequenceNumber == 2 &&
           records.value()[1].type == AsterKV::Wal::WalRecordType::Del &&
           records.value()[1].key == "username" &&
           records.value()[1].value.empty();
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
    if (!runTest("testReadsEmptyFile", testReadsEmptyFile)) {
        return 1;
    }

    if (!runTest("testReadsSingleSetRecord", testReadsSingleSetRecord)) {
        return 1;
    }

    if (!runTest("testReadsMultipleRecordsInOrder", testReadsMultipleRecordsInOrder)) {
        return 1;
    }

    if (!runTest("testReadsCurrentV2Records", testReadsCurrentV2Records)) {
        return 1;
    }

    if (!runTest("testReadsCrLfRecords", testReadsCrLfRecords)) {
        return 1;
    }

    if (!runTest("testReaderClassReadsRecords", testReaderClassReadsRecords)) {
        return 1;
    }

    if (!runTest("testRejectsEmptyPath", testRejectsEmptyPath)) {
        return 1;
    }

    if (!runTest("testRejectsMissingFile", testRejectsMissingFile)) {
        return 1;
    }

    if (!runTest("testRejectsInvalidRecordLine", testRejectsInvalidRecordLine)) {
        return 1;
    }

    if (!runTest("testRejectsEmptyRecordLine", testRejectsEmptyRecordLine)) {
        return 1;
    }

    if (!runTest("testRejectsSecondInvalidRecordLine", testRejectsSecondInvalidRecordLine)) {
        return 1;
    }

    if (!runTest("testRejectsChecksumMismatchWithDiagnostic", testRejectsChecksumMismatchWithDiagnostic)) {
        return 1;
    }

    if (!runTest(
        "testRejectsDuplicateSequenceWithDiagnostic",
        testRejectsDuplicateSequenceWithDiagnostic)) {
        return 1;
        }

    if (!runTest(
            "testRejectsSequenceGapWithDiagnostic",
            testRejectsSequenceGapWithDiagnostic)) {
        return 1;
            }

    if (!runTest(
            "testRejectsOutOfOrderSequenceWithDiagnostic",
            testRejectsOutOfOrderSequenceWithDiagnostic)) {
        return 1;
            }

    return 0;
}
