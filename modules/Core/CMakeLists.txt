# Core: simulation logic, components and GUI, built as a static library.
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE CORE_HEADERS CONFIGURE_DEPENDS include/*.h include/*.hpp)

add_library(Core STATIC ${CORE_SOURCES} ${CORE_HEADERS})

target_include_directories(Core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(Core PUBLIC
    raylib
    imgui
    nlohmann_json::nlohmann_json
)

# Last-resort asset location for development builds (see core/Util/Paths.h). Installed and
# packaged builds find assets relative to the executable instead.
target_compile_definitions(Core PRIVATE DIGIKROM_SOURCE_ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets")

enable_compiler_warnings(Core)
