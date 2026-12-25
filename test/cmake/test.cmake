include_guard(GLOBAL)

enable_testing()

set(_TQDF_TEST_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}")

set(_TQDF_TEST_MODULES
    "${_TQDF_TEST_CMAKE_DIR}/test_ctypes.cmake"
    "${_TQDF_TEST_CMAKE_DIR}/test_rust.cmake"
)

foreach(_tqdf_test_module IN LISTS _TQDF_TEST_MODULES)
    if(EXISTS "${_tqdf_test_module}")
        include("${_tqdf_test_module}")
    else()
        message(WARNING "Test module not found: ${_tqdf_test_module}")
    endif()
endforeach()