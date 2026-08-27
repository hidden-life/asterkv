add_executable(asterkv_snapshot_record_tests
        snapshot_record_test.cpp
)

target_link_libraries(asterkv_snapshot_record_tests
        PRIVATE
        AsterKV::Snapshot
)

asterkvApplyCompilerOptions(asterkv_snapshot_record_tests)

add_test(
        NAME asterkv_snapshot_record_tests
        COMMAND asterkv_snapshot_record_tests
)

add_executable(asterkv_snapshot_record_codec_tests
        snapshot_record_codec_test.cpp
)

target_link_libraries(asterkv_snapshot_record_codec_tests
        PRIVATE
        AsterKV::Snapshot
)

asterkvApplyCompilerOptions(asterkv_snapshot_record_codec_tests)

add_test(
        NAME asterkv_snapshot_record_codec_tests
        COMMAND asterkv_snapshot_record_codec_tests
)
