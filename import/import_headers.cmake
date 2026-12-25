set(
    PROJECT_HEADERS
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/tqd.hpp
    # Guard
    ${PROJECT_SOURCE_DIR}/guard/include/garbage_type.hpp
    ${PROJECT_SOURCE_DIR}/guard/include/garbage_trace.hpp
    ${PROJECT_SOURCE_DIR}/guard/include/garbage_heap.hpp
    ${PROJECT_SOURCE_DIR}/guard/include/garbage_root.hpp
    ${PROJECT_SOURCE_DIR}/guard/include/garbage_phases.hpp
    ${PROJECT_SOURCE_DIR}/guard/include/garbage_collector.hpp
    # Parse Model
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_commentresult.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_multicommentresult.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_headerkind.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_headerresult.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_subheaderresult.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_result.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_error.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_type_outpud.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_template_field.hpp
    ${PROJECT_SOURCE_DIR}/parse/model/include/parse_mdl_template_directive.hpp
    # Parse
    ${PROJECT_SOURCE_DIR}/parse/include/template.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/value_node.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_header.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_sub_header.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_commend.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_multi_command.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_type.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parser.hpp
    # Type
    ${PROJECT_SOURCE_DIR}/type/include/type_bool.hpp
    ${PROJECT_SOURCE_DIR}/type/include/type_int.hpp
    ${PROJECT_SOURCE_DIR}/type/include/type_float.hpp
    ${PROJECT_SOURCE_DIR}/type/include/type_list.hpp
    ${PROJECT_SOURCE_DIR}/type/include/type_string.hpp
    ${PROJECT_SOURCE_DIR}/type/include/type_registry.hpp
    # Type Model
    ${PROJECT_SOURCE_DIR}/type/model/include/type_mdl_code.hpp
    ${PROJECT_SOURCE_DIR}/type/model/include/type_mdl_spec.hpp
    # File
    ${PROJECT_SOURCE_DIR}/io/include/io_writer.hpp
    ${PROJECT_SOURCE_DIR}/io/include/io_reader.hpp
    ${PROJECT_SOURCE_DIR}/io/include/io_json_to_tqd.hpp
    ${PROJECT_SOURCE_DIR}/io/include/io_tqd_to_json.hpp
    ${PROJECT_SOURCE_DIR}/io/include/io_bin_to_tqd.hpp
    ${PROJECT_SOURCE_DIR}/io/include/io_tqd_to_bin.hpp
    # Query
    ${PROJECT_SOURCE_DIR}/query/include/section_query.hpp
    ${PROJECT_SOURCE_DIR}/query/include/value_ref.hpp
    # Test
    ${PROJECT_DIR}/test/include/test_io.hpp
    ${PROJECT_DIR}/test/include/test_io_convert.hpp
    ${PROJECT_DIR}/test/include/test_parser.hpp
    ${PROJECT_DIR}/test/include/test_type.hpp
)