#include <asterkv/snapshot/snapshot_record_codec.h>

#include <asterkv/core/status.h>
#include <asterkv/wal/wal_checksum.h>

#include <array>
#include <charconv>
#include <cstdint>
#include <string>
#include <system_error>
#include <vector>

namespace AsterKV::Snapshot {
    namespace {
        [[nodiscard]] bool isHexDigit(char value) noexcept {
            return (value >= '0' && value <= '9') ||
                    (value >= 'a' && value <= 'f') ||
                    (value >= 'A' && value <= 'F');
        }

        [[nodiscard]] Core::Result<std::uint8_t> fromHex(char value) {
            if (value >= '0' && value <= '9') {
                return Core::Result<std::uint8_t>::success(
                    static_cast<std::uint8_t>(value - '0')
                );
            }

            if (value >= 'a' && value <= 'f') {
                return Core::Result<std::uint8_t>::success(
                    static_cast<std::uint8_t>(10 + value - 'a')
                );
            }

            if (value >= 'A' && value <= 'F') {
                return Core::Result<std::uint8_t>::success(
                    static_cast<std::uint8_t>(10 + value - 'A')
                );
            }

            return Core::Result<std::uint8_t>::failure(
                Core::Status::invalidArgument("invalid snapshot hex digit")
            );
        }

        [[nodiscard]] std::string hexEncode(std::string_view value) {
            constexpr std::array<char, 16> digits {
                '0', '1', '2', '3',
                '4', '5', '6', '7',
                '8', '9', 'a', 'b',
                'c', 'd', 'e', 'f'
            };

            std::string out;
            out.reserve(value.size() * 2);

            for (const char ch : value) {
                const auto byte = static_cast<unsigned char>(ch);
                out.push_back(
                    digits[static_cast<std::size_t>((byte >> 4U) & 0x0FU)]
                );
                out.push_back(
                    digits[static_cast<std::size_t>(byte & 0x0FU)]
                );
            }

            return out;
        }

        [[nodiscard]] Core::Result<std::string> hexDecode(std::string_view value) {
            if (value.empty()) {
                return Core::Result<std::string>::failure(
                    Core::Status::invalidArgument("snapshot hex value must not be empty")
                );
            }

            if ((value.size() % 2U) != 0U) {
                return Core::Result<std::string>::failure(
                    Core::Status::invalidArgument("snapshot hex value must contain event number of digits")
                );
            }

            std::string out;
            out.reserve(value.size() / 2U);

            for (std::size_t idx = 0; idx < value.size(); idx += 2U) {
                if (!isHexDigit(value[idx]) || !isHexDigit(value[idx + 1U])) {
                    return Core::Result<std::string>::failure(
                        Core::Status::invalidArgument("snapshot hex value contains invalid digit")
                    );
                }

                Core::Result<std::uint8_t> high = fromHex(value[idx]);
                if (high.isError()) {
                    return Core::Result<std::string>::failure(high.status());
                }

                Core::Result<std::uint8_t> low = fromHex(value[idx + 1U]);
                if (low.isError()) {
                    return Core::Result<std::string>::failure(low.status());
                }

                const auto byte = static_cast<char>(
                    static_cast<std::uint8_t>(static_cast<std::uint8_t>(high.value() << 4U) | low.value())
                );

                out.push_back(byte);
            }

            return Core::Result<std::string>::success(out);
        }

        [[nodiscard]] std::string stripLineEnding(std::string_view value) {
            std::string out {value};

            if (!out.empty() && out.back() == '\n') {
                out.pop_back();
            }

            if (!out.empty() && out.back() == '\r') {
                out.pop_back();
            }

            return out;
        }

        [[nodiscard]] std::vector<std::string_view> splitBySingleSpaces(std::string_view value) {
            std::vector<std::string_view> parts;
            std::size_t start = 0;
            while (start <= value.size()) {
                const std::size_t end = value.find(' ', start);
                if (end == std::string_view::npos) {
                    parts.push_back(value.substr(start));
                    break;
                }

                parts.push_back(value.substr(start, end - start));
                start = end + 1U;
            }

            return parts;
        }

        [[nodiscard]] bool hasEmptyPart(const std::vector<std::string_view> &parts) noexcept {
            for (const std::string_view part : parts) {
                if (part.empty()) {
                    return true;
                }
            }

            return false;
        }

        [[nodiscard]] Core::Result<std::uint64_t> parseUnsigned64(std::string_view value, std::string_view fieldName) {
            if (value.empty()) {
                std::string message {fieldName};
                message.append(" must not be empty");

                return Core::Result<std::uint64_t>::failure(Core::Status::invalidArgument(message));
            }

            std::uint64_t parsedValue = 0;
            const char *begin = value.data();
            const char *end = value.data() + value.size();
            const std::from_chars_result result = std::from_chars(begin, end, parsedValue);
            if (result.ec != std::errc() || result.ptr != end) {
                std::string message {fieldName};
                message.append(" must be an unsigned integer");

                return Core::Result<std::uint64_t>::failure(Core::Status::invalidArgument(message));
            }

            return Core::Result<std::uint64_t>::success(parsedValue);
        }

        [[nodiscard]] std::string buildHeaderPayload(SnapshotWalSequenceNumber lastSequenceNumber, SnapshotEntryCount count) {
            std::string payload;
            payload.append(snapshotRecordTypeToString(SnapshotRecordType::Header));
            payload.push_back(' ');
            payload.append(std::to_string(lastSequenceNumber));
            payload.push_back(' ');
            payload.append(std::to_string(count));

            return payload;
        }

        [[nodiscard]] std::string buildEntryPayload(std::string_view keyHex, std::string_view valueHex) {
            std::string payload;
            payload.append(snapshotRecordTypeToString(SnapshotRecordType::Entry));
            payload.push_back(' ');
            payload.append(keyHex);
            payload.push_back(' ');
            payload.append(valueHex);

            return payload;
        }

        [[nodiscard]] std::string buildPayload(const SnapshotRecord &record) {
            switch (record.type) {
                case SnapshotRecordType::Header:
                    return buildHeaderPayload(record.lastWalSequenceNumber, record.entryCount);
                case SnapshotRecordType::Entry:
                    return buildEntryPayload(hexEncode(record.key), hexEncode(record.value));
            }

            return {};
        }

        [[nodiscard]] Core::Status validateChecksum(std::string_view payload, std::string_view checksumHex) {
            Core::Result<Wal::WalChecksum> stored = Wal::fromHex(checksumHex);
            if (stored.isError()) {
                return stored.status();
            }

            const Wal::WalChecksum computed = Wal::compute(payload);
            if (stored.value() != computed) {
                return Core::Status::invalidArgument("snapshot record checksum mismatch");
            }

            return Core::Status::ok();
        }

        [[nodiscard]] Core::Result<SnapshotRecord> deserializeHeader(const std::vector<std::string_view> &parts) {
            if (parts.size() != 5 || hasEmptyPart(parts)) {
                return Core::Result<SnapshotRecord>::failure(
                    Core::Status::invalidArgument("serialized snapshot header record must contain 5 fields")
                );
            }

            Core::Result<std::uint64_t> lastWalSequenceNumber = parseUnsigned64(parts[2], "snapshot last WAL sequence number");
            if (lastWalSequenceNumber.isError()) {
                return Core::Result<SnapshotRecord>::failure(
                    lastWalSequenceNumber.status()
                );
            }

            Core::Result<std::uint64_t> entryCount = parseUnsigned64(parts[3], "snapshot entry count");
            if (entryCount.isError()) {
                return Core::Result<SnapshotRecord>::failure(entryCount.status());
            }

            const std::string payload = buildHeaderPayload(lastWalSequenceNumber.value(), entryCount.value());

            const Core::Status checksumStatus = validateChecksum(payload, parts[4]);
            if (!checksumStatus.isOk()) {
                return Core::Result<SnapshotRecord>::failure(checksumStatus);
            }

            SnapshotRecord record = makeSnapshotHeaderRecord(lastWalSequenceNumber.value(), entryCount.value());
            const Core::Status validationStatus = validateRecord(record);
            if (!validationStatus.isOk()) {
                return Core::Result<SnapshotRecord>::failure(validationStatus);
            }

            return Core::Result<SnapshotRecord>::success(record);
        }

        [[nodiscard]] Core::Result<SnapshotRecord> deserializeEntry(const std::vector<std::string_view> &parts) {
            if (parts.size() != 5 || hasEmptyPart(parts)) {
                return Core::Result<SnapshotRecord>::failure(
                    Core::Status::invalidArgument("serialized snapshot entry record must contain 5 fields")
                );
            }

            const std::string payload = buildEntryPayload(parts[2], parts[3]);
            const Core::Status checksumStatus = validateChecksum(payload, parts[4]);
            if (!checksumStatus.isOk()) {
                return Core::Result<SnapshotRecord>::failure(checksumStatus);
            }

            Core::Result<std::string> key = hexDecode(parts[2]);
            if (key.isError()) {
                return Core::Result<SnapshotRecord>::failure(key.status());
            }

            Core::Result<std::string> value = hexDecode(parts[3]);
            if (value.isError()) {
                return Core::Result<SnapshotRecord>::failure(value.status());
            }

            SnapshotRecord record = makeSnapshotEntryRecord(key.value(), value.value());
            const Core::Status validationStatus = validateRecord(record);
            if (!validationStatus.isOk()) {
                return Core::Result<SnapshotRecord>::failure(validationStatus);
            }

            return Core::Result<SnapshotRecord>::success(record);
        }
    }

    Core::Result<std::string> serialize(const SnapshotRecord &record) {
        const Core::Status validationStatus = validateRecord(record);
        if (!validationStatus.isOk()) {
            return Core::Result<std::string>::failure(validationStatus);
        }

        const std::string payload = buildPayload(record);
        const std::string checksumHex = Wal::toHex(Wal::compute(payload));
        std::string out;
        out.reserve(currentSnapshotRecordFormatVersion.size() + payload.size() + checksumHex.size() + 3U);
        out.append(currentSnapshotRecordFormatVersion);
        out.push_back(' ');
        out.append(payload);
        out.push_back(' ');
        out.append(checksumHex);
        out.push_back('\n');

        return Core::Result<std::string>::success(out);
    }

    Core::Result<SnapshotRecord> deserialize(std::string_view serialized) {
        const std::string stripped = stripLineEnding(serialized);
        if (stripped.empty()) {
            return Core::Result<SnapshotRecord>::failure(
                Core::Status::invalidArgument("serialized snapshot record is empty")
            );
        }

        const std::vector<std::string_view> parts = splitBySingleSpaces(stripped);
        if (parts.empty() || parts[0].empty()) {
            return Core::Result<SnapshotRecord>::failure(
                Core::Status::invalidArgument("serialized snapshot record version is empty")
            );
        }

        if (parts[0] != currentSnapshotRecordFormatVersion) {
            return Core::Result<SnapshotRecord>::failure(
                Core::Status::invalidArgument("unsupported snapshot record format version")
            );
        }

        if (parts.size() < 2 || parts[1].empty()) {
            return Core::Result<SnapshotRecord>::failure(
                Core::Status::invalidArgument("serialized snapshot record type is empty")
            );
        }

        Core::Result<SnapshotRecordType> type = snapshotRecordTypeFromString(parts[1]);
        if (type.isError()) {
            return Core::Result<SnapshotRecord>::failure(type.status());
        }

        switch (type.value()) {
            case SnapshotRecordType::Header:
                return deserializeHeader(parts);
            case SnapshotRecordType::Entry:
                return deserializeEntry(parts);
        }

        return Core::Result<SnapshotRecord>::failure(
            Core::Status::invalidArgument("unknown snapshot record type")
        );
    }
}
