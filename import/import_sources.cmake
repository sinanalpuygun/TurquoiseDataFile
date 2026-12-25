set(
    PROJECT_SOURCES
    ${PROJECT_SOURCE_DIR}/tqd.cpp
    # MAIN
    ${PROJECT_SOURCE_DIR}/main.cpp
    # Parser
    ${PROJECT_SOURCE_DIR}/parse/src/template.cpp
    ${PROJECT_SOURCE_DIR}/parse/src/parse_header.cpp
    ${PROJECT_SOURCE_DIR}/parse/src/parse_sub_header.cpp
    ${PROJECT_SOURCE_DIR}/parse/src/parse_commend.cpp
    ${PROJECT_SOURCE_DIR}/parse/src/parse_multi_command.cpp
    ${PROJECT_SOURCE_DIR}/parse/src/parse_type.cpp
    ${PROJECT_SOURCE_DIR}/parse/src/parser.cpp
    # Type
    ${PROJECT_SOURCE_DIR}/type/src/type_bool.cpp
    ${PROJECT_SOURCE_DIR}/type/src/type_int.cpp
    ${PROJECT_SOURCE_DIR}/type/src/type_float.cpp
    ${PROJECT_SOURCE_DIR}/type/src/type_list.cpp
    ${PROJECT_SOURCE_DIR}/type/src/type_string.cpp
    ${PROJECT_SOURCE_DIR}/type/src/type_registry.cpp
    # File
    ${PROJECT_SOURCE_DIR}/io/src/io_writer.cpp
    ${PROJECT_SOURCE_DIR}/io/src/io_reader.cpp
    ${PROJECT_SOURCE_DIR}/io/src/io_json_to_tqd.cpp
    ${PROJECT_SOURCE_DIR}/io/src/io_tqd_to_json.cpp
    ${PROJECT_SOURCE_DIR}/io/src/io_bin_to_tqd.cpp
    ${PROJECT_SOURCE_DIR}/io/src/io_tqd_to_bin.cpp
    # Query
    ${PROJECT_SOURCE_DIR}/query/src/section_query.cpp
    ${PROJECT_SOURCE_DIR}/query/src/value_ref.cpp
    # Test
    ${PROJECT_DIR}/test/src/test_io.cpp
    ${PROJECT_DIR}/test/src/test_io_convert.cpp
    ${PROJECT_DIR}/test/src/test_parser.cpp
    ${PROJECT_DIR}/test/src/test_type.cpp
)