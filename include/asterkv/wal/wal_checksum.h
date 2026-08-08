#ifndef ASTERKV_WAL_WAL_CHECKSUM_H
#define ASTERKV_WAL_WAL_CHECKSUM_H

#include <cstdint>
#include <string>
#include <string_view>

#include <asterkv/core/result.h>

namespace AsterKV::Wal {
    using WalChecksum = std::uint32_t;

    [[nodiscard]] WalChecksum compute(std::string_view data) noexcept;

    [[nodiscard]] std::string toHex(WalChecksum checksum);

    [[nodiscard]] Core::Result<WalChecksum> fromHex(std::string_view value);
}

#endif //ASTERKV_WAL_WAL_CHECKSUM_H
