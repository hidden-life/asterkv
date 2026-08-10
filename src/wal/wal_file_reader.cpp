#include <asterkv/wal/wal_file_reader.h>
#include <asterkv/wal/wal_record_codec.h>
#include <asterkv/wal/wal_sequence_validator.h>

#include <fstream>

namespace AsterKV::Wal {
    namespace {
        [[nodiscard]] WalRecoveryDiagnostic makeFileDiagnostic(
            WalRecoveryFailureKind kind,
            std::string_view path,
            std::string message
        ) {
            WalRecoveryDiagnostic diagnostic;
            diagnostic.kind = kind;
            diagnostic.filePath = std::string {path};
            diagnostic.message = std::move(message);

            return diagnostic;
        }

        [[nodiscard]] WalRecoveryDiagnostic makeLineDiagnostic(
            WalRecoveryFailureKind kind,
            std::string_view path,
            std::size_t lineNumber,
            std::string_view line,
            std::string message
        ) {
            WalRecoveryDiagnostic diagnostic;
            diagnostic.kind = kind;
            diagnostic.lineNumber = lineNumber;
            diagnostic.rawLine = line;
            diagnostic.message = std::move(message);
            diagnostic.filePath = std::string {path};

            return diagnostic;
        }

        [[nodiscard]] Core::Result<std::vector<WalRecord>> makeReadFailure(const WalRecoveryDiagnostic &diagnostic) {
            return Core::Result<std::vector<WalRecord>>::failure(makeWalRecoveryDiagnosticStatus(diagnostic));
        }
    }

    WalFileReader::WalFileReader(std::string path, WalRecoveryOptions options) :
        path_(std::move(path)),
        options_(options) {
    }

    const std::string &WalFileReader::path() const noexcept {
        return path_;
    }

    const WalRecoveryOptions &WalFileReader::options() const noexcept {
        return options_;
    }

    Core::Result<std::vector<WalRecord>> WalFileReader::readAll() const {
        return readRecordsFromFile(path_, options_);
    }

    Core::Result<std::vector<WalRecord>> readRecordsFromFile(std::string_view path, WalRecoveryOptions options) {
        switch (options.policy) {
            case WalRecoveryPolicy::FailFast:
                break;
        }

        if (path.empty()) {
            return makeReadFailure(
                makeFileDiagnostic(
                    WalRecoveryFailureKind::InvalidPath,
                    path,
                    "WAL file path must not be empty"
                )
            );
        }

        const std::string pathString {path};

        std::ifstream input {pathString, std::ios::binary};
        if (!input.is_open()) {
            return makeReadFailure(
                makeFileDiagnostic(
                    WalRecoveryFailureKind::OpenFailed,
                    path,
                    "failed to open WAL file for read"
                )
            );
        }

        std::vector<WalRecord> records;
        std::string line;
        std::size_t lineNumber = 0;

        while (std::getline(input, line)) {
            ++lineNumber;

            if (line.empty()) {
                return makeReadFailure(
                    makeLineDiagnostic(
                        WalRecoveryFailureKind::EmptyRecordLine,
                        path,
                        lineNumber,
                        line,
                        "WAL file contains empty record line"
                    )
                );
            }

            Core::Result<WalRecord> record = deserialize(line);
            if (record.isError()) {
                return makeReadFailure(
                    makeLineDiagnostic(
                        WalRecoveryFailureKind::RecordParseFailed,
                        path,
                        lineNumber,
                        line,
                        record.status().message()
                    )
                );
            }

            records.push_back(record.value());
        }

        if (input.bad()) {
            return makeReadFailure(
                makeFileDiagnostic(
                    WalRecoveryFailureKind::ReadFailed,
                    path,
                    "failed to read WAL file"
                )
            );
        }

        const Core::Status sequenceStatus = validateWalSequenceOrder(records, path);
        if (!sequenceStatus.isOk()) {
            return Core::Result<std::vector<WalRecord>>::failure(sequenceStatus);
        }

        return Core::Result<std::vector<WalRecord>>::success(std::move(records));
    }
}
