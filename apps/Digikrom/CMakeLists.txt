add_executable(Digikrom main.cpp)

target_link_libraries(Digikrom PRIVATE Core)

set_target_properties(Digikrom PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

enable_compiler_warnings(Digikrom)

# Keep a copy of the assets next to the binary so build/bin is self-contained.
add_custom_command(TARGET Digikrom POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${PROJECT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Digikrom>/assets
    COMMENT "Copying assets next to Digikrom"
)

# Install layout (must match the lookup order in core/Util/Paths.h).
include(GNUInstallDirs)
install(TARGETS Digikrom RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Digikrom)
if(WIN32)
    set(DIGIKROM_ASSETS_INSTALL_DIR ${CMAKE_INSTALL_BINDIR}/assets)
else()
    set(DIGIKROM_ASSETS_INSTALL_DIR ${CMAKE_INSTALL_DATADIR}/digikrom/assets)
endif()
install(DIRECTORY ${PROJECT_SOURCE_DIR}/assets/
    DESTINATION ${DIGIKROM_ASSETS_INSTALL_DIR}
    COMPONENT Digikrom
)
