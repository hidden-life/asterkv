#include <asterkv/core/result.h>
#include <asterkv/core/status.h>
#include <asterkv/core/version.h>
#include <asterkv/command/command.h>
#include <asterkv/protocol/parser.h>
#include <asterkv/storage/in_memory_storage.h>
#include <asterkv/storage/storage_engine.h>
#include <asterkv/execution/command_dispatcher.h>
#include <asterkv/protocol/response_serializer.h>
#include <asterkv/pipeline/local_pipeline.h>
#include <asterkv/network/tcp_endpoint.h>
#include <asterkv/network/tcp_server.h>
#include <asterkv/server/signal_shutdown_controller.h>
#include <asterkv/server/tcp_server_options.h>
#include <asterkv/server/tcp_server_runtime.h>
#include <asterkv/config/server_config.h>
#include <asterkv/logging/logger.h>
#include <asterkv/network/tcp_client.h>
#include <asterkv/client/response_renderer.h>
#include <asterkv/wal/wal_record.h>
#include <asterkv/wal/wal_record_codec.h>
#include <asterkv/wal/wal_file_writer.h>
#include <asterkv/wal/wal_file_reader.h>
#include <asterkv/wal/wal_replay.h>
#include <asterkv/wal/wal_backed_storage.h>
#include <asterkv/wal/wal_checksum.h>
#include <asterkv/wal/wal_recovery_diagnostic.h>
#include <asterkv/wal/wal_sequence_validator.h>
#include <asterkv/snapshot/snapshot_record.h>
#include <asterkv/snapshot/snapshot_record_codec.h>

#include <string>
#include <vector>

int main() {
    auto result = AsterKV::Core::Result<std::string>::success("value");
    if (!result.isOk()) {
        return 1;
    }

    const AsterKV::Core::Status status = AsterKV::Core::Status::ok();

    if (!status.isOk()) {
        return 1;
    }

    const AsterKV::Core::Version currentVersion = AsterKV::Core::version();
    if (currentVersion.major != 0) {
        return 1;
    }

    auto commandType = AsterKV::Command::commandTypeFromString("PING");
    if (!commandType.isOk()) {
        return 1;
    }

    auto commandRequest = AsterKV::Protocol::parseCommandLine("PING");
    if (!commandRequest.isOk()) {
        return 1;
    }

    AsterKV::Storage::InMemoryStorage storage;
    AsterKV::Execution::CommandDispatcher dispatcher{storage};
    auto cmdResponse = dispatcher.dispatch(commandRequest.value());
    if (!cmdResponse.isOk()) {
        return 1;
    }

    const std::string serialized = AsterKV::Protocol::serializeExecutionResult(cmdResponse);

    if (serialized != "+PONG\r\n") {
        return 1;
    }

    AsterKV::Pipeline::LocalPipeline pipeline{storage};

    if (pipeline.processLine("PING") != "+PONG\r\n") {
        return 1;
    }

    if (AsterKV::Logging::logLevelToString(AsterKV::Logging::LogLevel::Info) != "info") {
        return 1;
    }

    auto parsedLogLevel = AsterKV::Logging::logLevelFromString("warn");
    if (parsedLogLevel.isError()) {
        return 1;
    }

    if (parsedLogLevel.value() != AsterKV::Logging::LogLevel::Warn) {
        return 1;
    }

    auto endpoint = AsterKV::Network::parseTcpEndpoint("127.0.0.1:7721");
    if (!endpoint.isOk()) {
        return 1;
    }

    AsterKV::Network::TcpLineServer server {endpoint.value(), pipeline};
    if (server.endpoint().port != AsterKV::Network::defaultClientPort) {
        return 1;
    }

    const AsterKV::Server::TcpServerOptions options = AsterKV::Server::defaultServerOptions();
    if (options.endpoint.port != AsterKV::Network::defaultClientPort) {
        return 1;
    }

    if (options.logLevel != AsterKV::Logging::defaultLogLevel) {
        return 1;
    }

    if (options.clientIdleTimeoutSeconds != AsterKV::Network::defaultClientIdleTimeoutSeconds) {
        return 1;
    }

    if (options.maxClientWorkers != AsterKV::Network::defaultMaxClientWorkers) {
        return 1;
    }

    auto parsedConfig = AsterKV::Config::parseServerConfig(
        "listen = 127.0.0.1:7721\n"
        "max_clients = 128\n"
        "idle_timeout_seconds = 300\n"
        "log_level = warn\n"
    );

    if (parsedConfig.isError()) {
        return 1;
    }

    if (parsedConfig.value().logLevel != AsterKV::Logging::LogLevel::Warn) {
        return 1;
    }

    if (parsedConfig.value().endpoint.port != AsterKV::Network::defaultClientPort) {
        return 1;
    }

    const AsterKV::Wal::WalRecord publicWalRecord =
    AsterKV::Wal::makeSetRecord(1, "public_header_key", "public_header_value");

    if (!AsterKV::Wal::validateWalRecord(publicWalRecord).isOk()) {
        return 1;
    }

    if (AsterKV::Wal::walRecordTypeToString(publicWalRecord.type) != "set") {
        return 1;
    }

    const auto serializedPublicWalRecord =
        AsterKV::Wal::serialize(publicWalRecord);

    if (serializedPublicWalRecord.isError()) {
        return 1;
    }

    const auto deserializedPublicWalRecord =
        AsterKV::Wal::deserialize(serializedPublicWalRecord.value());

    if (deserializedPublicWalRecord.isError()) {
        return 1;
    }

    if (deserializedPublicWalRecord.value().key != publicWalRecord.key) {
        return 1;
    }

    if (deserializedPublicWalRecord.value().value != publicWalRecord.value) {
        return 1;
    }

    const AsterKV::Wal::WalFileWriterOptions publicWalWriterOptions{};

    const AsterKV::Wal::WalFileWriter publicWalWriter{
        "public_headers_test.wal",
        publicWalWriterOptions,
    };

    if (publicWalWriter.path().empty()) {
        return 1;
    }

    const AsterKV::Wal::WalFileWriterOptions publicWalSyncOptions{
        .syncPolicy = AsterKV::Wal::WalSyncPolicy::FsyncEveryWrite,
    };

    if (AsterKV::Wal::walSyncPolicyToString(
            publicWalSyncOptions.syncPolicy) != "fsync_every_write") {
        return 1;
            }

    const auto parsedPublicWalSyncPolicy =
        AsterKV::Wal::walSyncPolicyFromString("fsync_on_flush");

    if (parsedPublicWalSyncPolicy.isError()) {
        return 1;
    }

    if (parsedPublicWalSyncPolicy.value() !=
        AsterKV::Wal::WalSyncPolicy::FsyncOnFlush) {
        return 1;
    }

    const AsterKV::Wal::WalChecksum publicChecksum =
    AsterKV::Wal::compute("public wal checksum");

    const std::string publicChecksumHex =
        AsterKV::Wal::toHex(publicChecksum);

    if (publicChecksumHex.size() != 8) {
        return 1;
    }

    const auto parsedPublicChecksum =
        AsterKV::Wal::fromHex(publicChecksumHex);

    if (parsedPublicChecksum.isError()) {
        return 1;
    }

    if (parsedPublicChecksum.value() != publicChecksum) {
        return 1;
    }

    const AsterKV::Wal::WalRecoveryOptions publicRecoveryOptions{};

    if (publicRecoveryOptions.policy !=
        AsterKV::Wal::WalRecoveryPolicy::FailFast) {
        return 1;
        }

    if (AsterKV::Wal::walRecoveryPolicyToString(
            publicRecoveryOptions.policy) != "fail_fast") {
        return 1;
            }

    const auto parsedPublicRecoveryPolicy =
        AsterKV::Wal::walRecoveryPolicyFromString("fail_fast");

    if (parsedPublicRecoveryPolicy.isError()) {
        return 1;
    }

    AsterKV::Wal::WalRecoveryDiagnostic publicDiagnostic;
    publicDiagnostic.kind =
        AsterKV::Wal::WalRecoveryFailureKind::RecordParseFailed;
    publicDiagnostic.lineNumber = 1;
    publicDiagnostic.message = "public diagnostic";

    const std::string publicDiagnosticMessage =
        AsterKV::Wal::formatWalRecoveryDiagnostic(publicDiagnostic);

    if (publicDiagnosticMessage.find("kind=record_parse_failed") ==
        std::string::npos) {
        return 1;
        }

    const AsterKV::Wal::WalFileReader publicWalReader{
        "public_headers_test.wal",
    };

    if (publicWalReader.path().empty()) {
        return 1;
    }

    const AsterKV::Wal::WalSequenceValidationOptions
    publicSequenceValidationOptions{};

    if (publicSequenceValidationOptions.expectedFirstSequenceNumber != 1) {
        return 1;
    }

    const std::vector<AsterKV::Wal::WalRecord> publicSequenceRecords{
        AsterKV::Wal::makeSetRecord(1, "username", "alex"),
    };

    const AsterKV::Core::Status publicSequenceStatus =
        AsterKV::Wal::validateWalSequenceOrder(publicSequenceRecords);

    if (!publicSequenceStatus.isOk()) {
        return 1;
    }

    AsterKV::Storage::InMemoryStorage publicWalStorageEngine;

    AsterKV::Wal::InMemoryWalReplayTarget publicReplayTarget{
        publicWalStorageEngine,
    };

    if (!AsterKV::Wal::replayRecord(publicWalRecord, publicReplayTarget).isOk()) {
        return 1;
    }

    AsterKV::Wal::WalBackedStorage publicWalBackedStorage{
        publicWalStorageEngine,
        "public_headers_test.wal",
    };

    if (publicWalWriter.isOpen()) {
        return 1;
    }

    if (publicWalBackedStorage.filePath().empty()) {
        return 1;
    }

    const AsterKV::Snapshot::SnapshotRecord publicSnapshotHeader =
    AsterKV::Snapshot::makeSnapshotHeaderRecord(3, 2);

    if (!AsterKV::Snapshot::validateRecord(publicSnapshotHeader).isOk()) {
        return 1;
    }

    const AsterKV::Snapshot::SnapshotRecord publicSnapshotEntry =
        AsterKV::Snapshot::makeSnapshotEntryRecord("username", "alex");

    if (!AsterKV::Snapshot::validateRecord(publicSnapshotEntry).isOk()) {
        return 1;
    }

    const auto publicSerializedSnapshotEntry =
        AsterKV::Snapshot::serialize(publicSnapshotEntry);

    if (publicSerializedSnapshotEntry.isError()) {
        return 1;
    }

    const auto publicDeserializedSnapshotEntry =
        AsterKV::Snapshot::deserialize(publicSerializedSnapshotEntry.value());

    if (publicDeserializedSnapshotEntry.isError()) {
        return 1;
    }

    if (publicDeserializedSnapshotEntry.value().key != "username" ||
        publicDeserializedSnapshotEntry.value().value != "alex") {
        return 1;
        }

    AsterKV::Network::TcpLineClientOptions clientOptions {};
    if (clientOptions.ioTimeoutSeconds != AsterKV::Network::defaultTcpClientIOTimeoutSeconds) {
        return 1;
    }

    if (clientOptions.maxResponseBytes != AsterKV::Network::defaultTcpClientMaxResponseBytes) {
        return 1;
    }

    auto renderedClientResponse = AsterKV::Client::renderPrettyResponseText("+OK\n");

    if (renderedClientResponse.isError()) {
        return 1;
    }

    if (renderedClientResponse.value() != "OK\n") {
        return 1;
    }

    AsterKV::Server::SignalShutdownController::reset();
    if (AsterKV::Server::SignalShutdownController::stopRequested()) {
        return 1;
    }

    AsterKV::Server::TcpServerRuntime runtime {options};

    return runtime.endpoint().port == AsterKV::Network::defaultClientPort ? 0 : 1;
}
