if(TARGET tqdf_shared)
    find_program(CARGO_EXECUTABLE cargo)
    set(_TQDF_RUST_MANIFEST "${CMAKE_SOURCE_DIR}/test/tqdf_rust/Cargo.toml")

    if(CARGO_EXECUTABLE AND EXISTS "${_TQDF_RUST_MANIFEST}")
        add_test(
            NAME tqdf_rust_ffi_tests
            COMMAND
                ${CMAKE_COMMAND} -E env
                    "TQDF_BUILD_DIR=$<TARGET_FILE_DIR:tqdf_shared>"
                "${CARGO_EXECUTABLE}" test
                    --manifest-path "${_TQDF_RUST_MANIFEST}"
                    --test ffi_roundtrip
                    --
                    --nocapture
        )
        set_tests_properties(tqdf_rust_ffi_tests PROPERTIES
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/test/tqdf_rust"
            DEPENDS tqdf_shared
        )
    endif()
endif()