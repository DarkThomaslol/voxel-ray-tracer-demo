# ============================================================================
# lighting - Voxel Raytracing lighting
# ============================================================================

add_executable(lighting)

set_target_properties(lighting PROPERTIES
        FOLDER "Applications/SandBox"
)

# ============================================================================
# FILES
# ============================================================================

file(GLOB_RECURSE SOURCES "*.cpp")
file(GLOB_RECURSE HEADERS "*.h")

target_sources(lighting PRIVATE ${SOURCES} ${HEADERS})

# ============================================================================
# INCLUDE DIRECTORIES
# ============================================================================

target_include_directories(lighting PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/tmpl8/template
        ${CMAKE_SOURCE_DIR}/engine
        ${CMAKE_SOURCE_DIR}/lib/OpenCL/inc
        ${CMAKE_SOURCE_DIR}/lib/glad
        ${CMAKE_SOURCE_DIR}/lib/glfw/include
        ${CMAKE_SOURCE_DIR}/lib/zlib
)

# ============================================================================
# LINK LIBRARIES
# ============================================================================

# Link against tmpl8 and engine libraries
target_link_libraries(lighting PRIVATE tmpl8 engine)

# Find and link system libraries
target_link_libraries(lighting PRIVATE
        winmm.lib
        advapi32.lib
        user32.lib
        gdi32.lib
        shell32.lib
        OpenGL32.lib
)

# Link library directories
target_link_directories(lighting PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/glfw/lib-vc2022
        ${CMAKE_SOURCE_DIR}/lib/zlib
        ${CMAKE_SOURCE_DIR}/lib/OpenCL/lib
)

# Link third-party libraries
target_link_libraries(lighting PRIVATE
        glfw3.lib
        OpenCL.lib
        libz-static.lib
)

# ============================================================================
# COMPILER FLAGS
# ============================================================================

if(MSVC)
    # Common flags
    target_compile_options(lighting PRIVATE
            /W4                    # Warning level 4
            /EHsc                  # Synchronous exception handling
            /MP                    # Multi-processor compilation
    )

    # Debug configuration
    target_compile_options(lighting PRIVATE
            $<$<CONFIG:Debug>:/Zi>      # Debug information
            $<$<CONFIG:Debug>:/Od>      # Disable optimization
            $<$<CONFIG:Debug>:/RTC1>    # Enable runtime checks
    )

    # Release configuration
    target_compile_options(lighting PRIVATE
            $<$<CONFIG:Release>:/O2>         # Full optimization
            $<$<CONFIG:Release>:/Oi>         # Inline intrinsics
            $<$<CONFIG:Release>:/Ot>         # Favor speed
            $<$<CONFIG:Release>:/arch:AVX2>  # Advanced Vector Extensions 2
            $<$<CONFIG:Release>:/fp:fast>    # Fast floating point
    )

    # Runtime library settings
    target_compile_options(lighting PRIVATE
            $<$<CONFIG:Debug>:/MDd>     # Multithreaded Debug DLL
            $<$<CONFIG:Release>:/MD>    # Multithreaded DLL
    )

    # Disable buffer security check in release
    target_compile_options(lighting PRIVATE
            $<$<CONFIG:Release>:/GS->
    )
endif()

# ============================================================================
# PREPROCESSOR DEFINITIONS
# ============================================================================

target_compile_definitions(lighting PRIVATE
        _CRT_SECURE_NO_DEPRECATE
        _WINDOWS
        $<$<CONFIG:Debug>:WIN32>
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<CONFIG:Release>:WIN64>
        $<$<CONFIG:Release>:NDEBUG>
)

# ============================================================================
# LINKER FLAGS
# ============================================================================

if(MSVC)
    # Subsystem configuration (template.cpp provides main(), not WinMain)
    target_link_options(lighting PRIVATE /SUBSYSTEM:CONSOLE)

    # Disable ASLR for consistency
    target_link_options(lighting PRIVATE /DYNAMICBASE:NO)

    # Release-specific link flags
    target_link_options(lighting PRIVATE
            $<$<CONFIG:Release>:/OPT:REF>
            $<$<CONFIG:Release>:/OPT:ICF>
    )
endif()

# ============================================================================
# OUTPUT FILENAME CONFIGURATION
# ============================================================================

# Apply debug suffix for debug builds
set_target_properties(lighting PROPERTIES
        DEBUG_POSTFIX "_debug"
)