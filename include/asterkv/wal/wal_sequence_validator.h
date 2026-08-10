#ifndef ASTERKV_WAL_WAL_SEQUENCE_VALIDATOR_H
#define ASTERKV_WAL_WAL_SEQUENCE_VALIDATOR_H

#include <asterkv/core/status.h>
#include <asterkv/wal/wal_record.h>

#include <string_view>
#include <vector>

namespace AsterKV::Wal {
    struct WalSequenceValidationOptions final {
        WalSequenceNumber expectedFirstSequenceNumber = 1;
    };

    [[nodiscard]] Core::Status validateWalSequenceOrder(
        const std::vector<WalRecord> &records,
        std::string_view filePath = {},
        WalSequenceValidationOptions options = {}
        );
}

#endif //ASTERKV_WAL_WAL_SEQUENCE_VALIDATOR_H
