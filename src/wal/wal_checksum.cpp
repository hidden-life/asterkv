#include <asterkv/wal/wal_checksum.h>
#include <asterkv/core/status.h>

#include <array>

namespace AsterKV::Wal {
    namespace {
        constexpr WalChecksum crc32Polynomial = 0xEDB88320U;

        [[nodiscard]] bool isHexDigit(char value) noexcept {
            return (value >= '0' && value <= '9') ||
                    (value >= 'a' && value <= 'f') ||
                    (value >= 'A' && value <= 'F');
        }

        [[nodiscard]] Core::Result<std::uint8_t> fromHexDigit(char value) {
            if (value >= '0' && value <= '9') {
                return Core::Result<std::uint8_t>::success(static_cast<std::uint8_t>(value - '0'));
            }

            if (value >= 'a' && value <= 'f') {
                return Core::Result<std::uint8_t>::success(static_cast<std::uint8_t>(10 + value - 'a'));
            }

            if (value >= 'A' && value <= 'F') {
                return Core::Result<std::uint8_t>::success(static_cast<std::uint8_t>(10 + value - 'A'));
            }

            return Core::Result<std::uint8_t>::failure(Core::Status::invalidArgument("invalid WAL checksum hex digit"));
        }
    }

    WalChecksum compute(std::string_view data) noexcept {
        WalChecksum checksum = 0xFFFFFFFFU;

        for (const char ch: data) {
            const auto byte = static_cast<WalChecksum>(static_cast<unsigned char>(ch));
            checksum ^= byte;

            for (int bit = 0; bit < 8; ++bit) {
                const bool hasLowBit = (checksum & 1U) != 0U;
                checksum >>= 1U;
                if (hasLowBit) {
                    checksum ^= crc32Polynomial;
                }
            }
        }

        return checksum ^ 0xFFFFFFFFU;
    }

    std::string toHex(WalChecksum checksum) {
        constexpr std::array<char, 16> digits {
            '0', '1', '2', '3',
            '4', '5', '6', '7',
            '8', '9', 'a', 'b',
            'c', 'd', 'e', 'f'
        };

        constexpr std::array<unsigned, 8> shifts {
            28U, 24U, 20U, 16U, 12U, 8U, 4U, 0U,
        };

        std::string out;
        out.reserve(shifts.size());

        for (const unsigned shift : shifts) {
            const auto nibble = static_cast<std::uint8_t>((checksum >> shift) & 0x0FU);
            out.push_back(digits[static_cast<std::size_t>(nibble)]);
        }

        return out;
    }

    Core::Result<WalChecksum> fromHex(std::string_view value) {
        if (value.size() != 8) {
            return Core::Result<WalChecksum>::failure(
                Core::Status::invalidArgument("WAL checksum hex value must contain 8 digits")
                );
        }

        WalChecksum checksum = 0;

        for (const char ch : value) {
            if (!isHexDigit(ch)) {
                return Core::Result<WalChecksum>::failure(
                    Core::Status::invalidArgument("WAL checksum contains invalid hex digit")
                );
            }

            Core::Result<std::uint8_t> digit = fromHexDigit(ch);
            if (digit.isError()) {
                return Core::Result<WalChecksum>::failure(digit.status());
            }

            checksum = static_cast<WalChecksum>((checksum << 4U) | static_cast<WalChecksum>(digit.value()));
        }

        return Core::Result<WalChecksum>::success(checksum);
    }
}
