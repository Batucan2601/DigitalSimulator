add_executable(Digikrom main.cpp)

target_link_libraries(Digikrom PRIVATE Core)

set_target_properties(Digikrom PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

enable_compiler_warnings(Digikrom)
