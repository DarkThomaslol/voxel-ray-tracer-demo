# ============================================================================
# TMPL8 - Template Engine Library (Static Library)
# ============================================================================

enable_language(C CXX)
add_library(tmpl8 STATIC)

set_target_properties(tmpl8 PROPERTIES
        FOLDER "Libraries"
)

# ============================================================================
# SOURCE FILES
# ============================================================================

# Compile glad.c as C, not C++
set_source_files_properties(
        ${CMAKE_SOURCE_DIR}/lib/glad/src/glad.c
        PROPERTIES LANGUAGE C
)

target_sources(tmpl8 PRIVATE
        # Template/Engine sources
        template/tmpl8math.cpp
        template/surface.cpp
        template/opengl.cpp
        template/opencl.cpp
        template/app.cpp
        template/template.cpp

        # ImGui sources
        ${CMAKE_SOURCE_DIR}/lib/imgui/imgui.cpp
        ${CMAKE_SOURCE_DIR}/lib/imgui/imgui_draw.cpp
        ${CMAKE_SOURCE_DIR}/lib/imgui/imgui_tables.cpp
        ${CMAKE_SOURCE_DIR}/lib/imgui/imgui_widgets.cpp
        ${CMAKE_SOURCE_DIR}/lib/imgui/imgui_impl_glfw.cpp
        ${CMAKE_SOURCE_DIR}/lib/imgui/imgui_impl_opengl3.cpp

        # Glad
        ${CMAKE_SOURCE_DIR}/lib/glad/src/glad.c
)

# ============================================================================
# PUBLIC HEADERS (exposed to consumers)
# ============================================================================

target_sources(tmpl8 PUBLIC
        FILE_SET HEADERS
        BASE_DIRS .
        FILES
        template/common.h
        template/opencl.h
        template/opengl.h
        template/template.h
        template/surface.h
        template/tmpl8math.h
        template/app.h
)

target_sources(tmpl8 PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_SOURCE_DIR}/lib/glad/include
        FILES
        ${CMAKE_SOURCE_DIR}/lib/glad/include/glad.h
        ${CMAKE_SOURCE_DIR}/lib/glad/include/khrplatform.h
)

# ============================================================================
# INCLUDE DIRECTORIES
# ============================================================================

target_include_directories(tmpl8 PUBLIC
        .
        template
        ${CMAKE_SOURCE_DIR}/lib/imgui
        ${CMAKE_SOURCE_DIR}/lib/glad/include
        ${CMAKE_SOURCE_DIR}/lib/glfw/include
        ${CMAKE_SOURCE_DIR}/lib/OpenCL/inc
        ${CMAKE_SOURCE_DIR}/lib/zlib
)

target_include_directories(tmpl8 PRIVATE
        ${CMAKE_SOURCE_DIR}/lib
        ${CMAKE_SOURCE_DIR}/lib/imgui
        ${CMAKE_SOURCE_DIR}/lib/glad
        ${CMAKE_SOURCE_DIR}/lib/glfw/include
        ${CMAKE_SOURCE_DIR}/lib/OpenCL/inc
        ${CMAKE_SOURCE_DIR}/lib/zlib
)

# ============================================================================
# COMPILER FLAGS
# ============================================================================

if(MSVC)
    # Common flags
    target_compile_options(tmpl8 PRIVATE
            /W4                    # Warning level 4
            /EHsc                  # Synchronous exception handling
            /MP                    # Multi-processor compilation
    )

    # Debug configuration
    target_compile_options(tmpl8 PRIVATE
            $<$<CONFIG:Debug>:/Zi>      # Debug information
            $<$<CONFIG:Debug>:/Od>      # Disable optimization
            $<$<CONFIG:Debug>:/RTC1>    # Enable runtime checks
    )

    # Release configuration
    target_compile_options(tmpl8 PRIVATE
            $<$<CONFIG:Release>:/O2>         # Full optimization
            $<$<CONFIG:Release>:/Oi>         # Inline intrinsics
            $<$<CONFIG:Release>:/Ot>         # Favor speed
            $<$<CONFIG:Release>:/arch:AVX2>  # Advanced Vector Extensions 2
            $<$<CONFIG:Release>:/fp:fast>    # Fast floating point
    )

    # Runtime library settings
    target_compile_options(tmpl8 PRIVATE
            $<$<CONFIG:Debug>:/MDd>     # Multithreaded Debug DLL
            $<$<CONFIG:Release>:/MD>    # Multithreaded DLL
    )

    # Disable buffer security check in release
    target_compile_options(tmpl8 PRIVATE
            $<$<CONFIG:Release>:/GS->
    )
endif()

# ============================================================================
# PREPROCESSOR DEFINITIONS
# ============================================================================

target_compile_definitions(tmpl8 PRIVATE
        _CRT_SECURE_NO_DEPRECATE
        _WINDOWS
        $<$<CONFIG:Debug>:WIN32>
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<CONFIG:Release>:WIN64>
        $<$<CONFIG:Release>:NDEBUG>
)