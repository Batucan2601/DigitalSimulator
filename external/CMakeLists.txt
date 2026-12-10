# Third-party dependencies, all pulled in as git submodules.
# Warnings are disabled for code we don't own.

# raylib
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(raylib)

# nlohmann/json (header only)
set(JSON_BuildTests OFF CACHE INTERNAL "")
add_subdirectory(json)

# Dear ImGui (docking branch) + rlImGui raylib backend + ImGuiFileDialog
add_library(imgui STATIC
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/imgui_demo.cpp
    imgui/misc/cpp/imgui_stdlib.cpp
    rlImGui/rlImGui.cpp
    ImGuiFileDialog/ImGuiFileDialog.cpp
)
target_include_directories(imgui SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/rlImGui
    ${CMAKE_CURRENT_SOURCE_DIR}/ImGuiFileDialog
)
target_link_libraries(imgui PUBLIC raylib)
target_compile_options(imgui PRIVATE $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-w>)
