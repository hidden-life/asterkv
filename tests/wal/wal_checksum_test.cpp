#include <asterkv/wal/wal_checksum.h>

#include <iostream>

namespace {

[[nodiscard]] bool testComputesKnownChecksum() {
    const AsterKV::Wal::WalChecksum checksum =
        AsterKV::Wal::compute(
            "1 set 757365726e616d65 616c6578");

    return AsterKV::Wal::toHex(checksum) == "8578e7b1";
}

[[nodiscard]] bool testChecksumToHexUsesEightLowercaseDigits() {
    return AsterKV::Wal::toHex(0x00000000U) == "00000000" &&
           AsterKV::Wal::toHex(0x0000000FU) == "0000000f" &&
           AsterKV::Wal::toHex(0xABCDEF12U) == "abcdef12";
}

[[nodiscard]] bool testParsesChecksumHex() {
    const auto checksum = AsterKV::Wal::fromHex("8578e7b1");

    return checksum.isOk() && checksum.value() == 0x8578E7B1U;
}

[[nodiscard]] bool testParsesUppercaseChecksumHex() {
    const auto checksum = AsterKV::Wal::fromHex("8578E7B1");

    return checksum.isOk() && checksum.value() == 0x8578E7B1U;
}

[[nodiscard]] bool testRejectsShortChecksumHex() {
    return AsterKV::Wal::fromHex("8578").isError();
}

[[nodiscard]] bool testRejectsLongChecksumHex() {
    return AsterKV::Wal::fromHex("8578e7b100").isError();
}

[[nodiscard]] bool testRejectsInvalidChecksumHex() {
    return AsterKV::Wal::fromHex("8578e7bz").isError();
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
    if (!runTest("testComputesKnownChecksum", testComputesKnownChecksum)) {
        return 1;
    }

    if (!runTest(
            "testChecksumToHexUsesEightLowercaseDigits",
            testChecksumToHexUsesEightLowercaseDigits)) {
        return 1;
    }

    if (!runTest("testParsesChecksumHex", testParsesChecksumHex)) {
        return 1;
    }

    if (!runTest(
            "testParsesUppercaseChecksumHex",
            testParsesUppercaseChecksumHex)) {
        return 1;
    }

    if (!runTest("testRejectsShortChecksumHex", testRejectsShortChecksumHex)) {
        return 1;
    }

    if (!runTest("testRejectsLongChecksumHex", testRejectsLongChecksumHex)) {
        return 1;
    }

    if (!runTest(
            "testRejectsInvalidChecksumHex",
            testRejectsInvalidChecksumHex)) {
        return 1;
    }

    return 0;
}
