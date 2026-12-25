find_package(Python3 COMPONENTS Interpreter QUIET)

if(Python3_Interpreter_FOUND AND TARGET tqdf_shared)
    add_test(
        NAME tqdf_buffer_ctypes
        COMMAND "${Python3_EXECUTABLE}" -m unittest test/src/test_tqd_buffer_ctypes.py -v
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(tqdf_buffer_ctypes PROPERTIES
        ENVIRONMENT "TQDF_SHARED_LIB=$<TARGET_FILE:tqdf_shared>"
        DEPENDS tqdf_shared
    )
endif()