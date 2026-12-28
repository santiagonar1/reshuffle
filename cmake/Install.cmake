# Default the install prefix to <reshuffle>/install, but only when reshuffle is built on its own: as part of another
# project, the install prefix belongs to that project and must not be changed.
# Note that it is not CMAKE_INSTALL_PREFIX we are checking here
if (PROJECT_IS_TOP_LEVEL)
    if (DEFINED CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
        message(
                STATUS
                "CMAKE_INSTALL_PREFIX is not set\n"
                "Default value: ${CMAKE_INSTALL_PREFIX}\n"
                "Will set it to ${PROJECT_SOURCE_DIR}/install"
        )
        set(CMAKE_INSTALL_PREFIX
                "${PROJECT_SOURCE_DIR}/install"
                CACHE PATH "Where the library will be installed to" FORCE
        )
    else ()
        message(
                STATUS
                "CMAKE_INSTALL_PREFIX was already set\n"
                "Current value: ${CMAKE_INSTALL_PREFIX}"
        )
    endif ()
endif ()

# note that ${public_headers} has to be in quotes
set_target_properties(${PROJECT_NAME} PROPERTIES PUBLIC_HEADER "${MY_PUBLIC_HEADERS}")

# install the target and create export-set
install(TARGETS ${PROJECT_NAME}
        EXPORT "${PROJECT_NAME}Targets"
        # these get default values from GNUInstallDirs, no need to set them
        #RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} # bin
        #LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} # lib
        #ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} # lib
        # except for public headers, as we want them to be inside a library folder
        PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME} # include/SomeLibrary
        # The include directory of consumers is set by $<INSTALL_INTERFACE:...> in target_include_directories
)

# Where the CMake package files (config, version and targets) are installed, following the usual
# <prefix>/lib/cmake/<package> layout that find_package searches
set(RESHUFFLE_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}")

# generate and install export file
install(EXPORT "${PROJECT_NAME}Targets"
        FILE "${PROJECT_NAME}Targets.cmake"
        NAMESPACE ${namespace}::
        DESTINATION ${RESHUFFLE_INSTALL_CMAKEDIR}
)

include(CMakePackageConfigHelpers)

# generate the version file for the config file
write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
        COMPATIBILITY SameMinorVersion
)

# create config file
configure_package_config_file(${CMAKE_CURRENT_SOURCE_DIR}/Config.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
        INSTALL_DESTINATION ${RESHUFFLE_INSTALL_CMAKEDIR}
)

# install config files
install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
        DESTINATION ${RESHUFFLE_INSTALL_CMAKEDIR}
)