# Shared warning settings for project targets (not third-party code).
function(enable_compiler_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Werror
            -Wno-missing-field-initializers
        )
    elseif(MSVC)
        # TODO: enable /W4 /WX once the code base is clean under MSVC.
        target_compile_options(${target} PRIVATE /W3)
    endif()
endfunction()
