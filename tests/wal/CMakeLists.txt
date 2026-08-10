add_executable(asterkv_wal_record_tests
        wal_record_test.cpp
)

target_link_libraries(asterkv_wal_record_tests
        PRIVATE
            AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_record_tests)

add_test(
        NAME asterkv_wal_record_tests
        COMMAND asterkv_wal_record_tests
)

add_executable(asterkv_wal_record_codec_tests
        wal_record_codec_test.cpp
)

target_link_libraries(asterkv_wal_record_codec_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_record_codec_tests)

add_test(
        NAME asterkv_wal_record_codec_tests
        COMMAND asterkv_wal_record_codec_tests
)

add_executable(asterkv_wal_file_writer_tests
        wal_file_writer_test.cpp
)

target_link_libraries(asterkv_wal_file_writer_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_file_writer_tests)

add_test(
        NAME asterkv_wal_file_writer_tests
        COMMAND asterkv_wal_file_writer_tests
)

add_executable(asterkv_wal_file_reader_tests
        wal_file_reader_test.cpp
)

target_link_libraries(asterkv_wal_file_reader_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_file_reader_tests)

add_test(
        NAME asterkv_wal_file_reader_tests
        COMMAND asterkv_wal_file_reader_tests
)

add_executable(asterkv_wal_replay_tests
        wal_replay_test.cpp
)

target_link_libraries(asterkv_wal_replay_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_replay_tests)

add_test(
        NAME asterkv_wal_replay_tests
        COMMAND asterkv_wal_replay_tests
)

add_executable(asterkv_wal_backed_storage_tests
        wal_backed_storage_test.cpp
)

target_link_libraries(asterkv_wal_backed_storage_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_backed_storage_tests)

add_test(
        NAME asterkv_wal_backed_storage_tests
        COMMAND asterkv_wal_backed_storage_tests
)

add_executable(asterkv_wal_checksum_tests
        wal_checksum_test.cpp
)

target_link_libraries(asterkv_wal_checksum_tests
        PRIVATE
            AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_checksum_tests)

add_test(
        NAME asterkv_wal_checksum_tests
        COMMAND asterkv_wal_checksum_tests
)

add_executable(asterkv_wal_recovery_diagnostics_tests
        wal_recovery_diagnostic_test.cpp
)

target_link_libraries(asterkv_wal_recovery_diagnostics_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_recovery_diagnostics_tests)

add_test(
        NAME asterkv_wal_recovery_diagnostics_tests
        COMMAND asterkv_wal_recovery_diagnostics_tests
)

add_executable(asterkv_wal_sequence_validator_tests
        wal_sequence_validator_test.cpp
)

target_link_libraries(asterkv_wal_sequence_validator_tests
        PRIVATE
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_wal_sequence_validator_tests)

add_test(
        NAME asterkv_wal_sequence_validator_tests
        COMMAND asterkv_wal_sequence_validator_tests
)
