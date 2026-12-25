include_guard(GLOBAL)
if(TQDF_ENABLE_INSTALL)
    include(GNUInstallDirs)

    set(_TQDF_INSTALL_TARGETS tqdf)
    if(TQDF_BUILD_SHARED)
        list(APPEND _TQDF_INSTALL_TARGETS tqdf_shared)
    endif()

    install(TARGETS ${_TQDF_INSTALL_TARGETS}
        EXPORT tqdfTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(EXPORT tqdfTargets
        FILE tqdfTargets.cmake
        NAMESPACE TQDF::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tqdf
    )

    if(EXISTS "${PROJECT_SOURCE_DIR}/tqd.hpp")
        install(FILES "${PROJECT_SOURCE_DIR}/tqd.hpp"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tqdf
        )
    endif()

    if(EXISTS "${PROJECT_INCLUDE_DIR}/tqdf/tqd_c.h")
        install(FILES "${PROJECT_INCLUDE_DIR}/tqdf/tqd_c.h"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tqdf
        )
    endif()

    foreach(_inc_dir IN LISTS _TQDF_ALL_INCLUDE_DIRS)
        if(EXISTS "${_inc_dir}")
            install(DIRECTORY "${_inc_dir}/"
                DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tqdf/internal
                FILES_MATCHING
                    PATTERN "*.hpp"
                    PATTERN "*.h"
                    PATTERN "tqd.hpp" EXCLUDE
                    PATTERN "tqd_c.h" EXCLUDE
            )
        endif()
    endforeach()
endif()