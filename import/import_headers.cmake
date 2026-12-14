set(
    PROJECT_HEADERS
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
    # Parse
    ${PROJECT_SOURCE_DIR}/parse/include/value_node.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_header.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_sub_header.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_commend.hpp
    ${PROJECT_SOURCE_DIR}/parse/include/parse_multi_command.hpp
    
)