# ============================================================================
# Engine Library (Raytracing Engine)
# ============================================================================

add_library(engine STATIC)

set_target_properties(engine PROPERTIES
        FOLDER "Libraries"
)

# ============================================================================
# SOURCE FILES
# ============================================================================

target_sources(engine PRIVATE
        # audio
        src/audio/audio_player.cpp

        # physics
        src/physics/physics_manager.cpp

        # rendering
        src/rendering/camera.cpp
        src/rendering/reprojector.cpp
        src/rendering/skydome.cpp
        # materials
        src/rendering/materials/material_editor.cpp
        src/rendering/materials/material_manager.cpp

        # scene
        src/scene/scene_loader.cpp
        src/scene/scene.cpp
        # lights
        src/scene/lights/light_manager.cpp
        # primitives
        src/scene/primitives/primitive_manager.cpp
        src/scene/primitives/sphere.cpp
        src/scene/primitives/triangle.cpp
)

# ============================================================================
# PUBLIC HEADERS
# ============================================================================

target_sources(engine PUBLIC
        FILE_SET HEADERS
        BASE_DIRS .
        FILES

        # audio
        include/audio/audio_player.h

        # core
        include/core/ray.h
        include/core/hit_info.h
        include/core/sampling.h

        # physics
        include/physics/physics_manager.h

        # rendering
        include/rendering/camera.h
        include/rendering/reprojector.h
        include/rendering/blue_noise.h
        include/rendering/skydome.h
        # materials
        include/rendering/materials/material_editor.h
        include/rendering/materials/material_manager.h
        include/rendering/materials/material.h
        # brdf
        include/rendering/materials/brdf/brdf_common.h
        include/rendering/materials/brdf/brdf_distribution.h
        include/rendering/materials/brdf/brdf_evaluation.h
        include/rendering/materials/brdf/brdf_geometry.h
        include/rendering/materials/brdf/brdf_metal_ior.h
        include/rendering/materials/brdf/brdf_sampling.h
        include/rendering/materials/brdf/brdf_sampling_uv.h
        include/rendering/materials/brdf/brdf_transmission.h
        include/rendering/materials/brdf/brdf.h
        # bsdf
        include/rendering/materials/bsdf/bsdf.h

        # scene
        include/scene/scene_loader.h
        include/scene/scene.h
        include/scene/spline.h
        # lights
        include/scene/lights/light_sample.h
        include/scene/lights/light_evaluator.h
        include/scene/lights/light_manager.h
        include/scene/lights/point_light.h
        include/scene/lights/spot_light.h
        include/scene/lights/directional_light.h
        # primitives
        include/scene/primitives/primitive_manager.h
        include/scene/primitives/primitive.h
        include/scene/primitives/sphere.h
        include/scene/primitives/triangle.h
)

# ============================================================================
# INCLUDE DIRECTORIES
# ============================================================================

target_include_directories(engine PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(engine PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/imgui
        ${CMAKE_SOURCE_DIR}/lib/OpenCL/inc
        ${CMAKE_SOURCE_DIR}/lib/glad
        ${CMAKE_SOURCE_DIR}/lib/glfw/include
        ${CMAKE_SOURCE_DIR}/lib/zlib
        ${CMAKE_SOURCE_DIR}/lib/tinybvh
        ${CMAKE_SOURCE_DIR}/lib/miniaudio
        ${CMAKE_SOURCE_DIR}/lib
)

target_link_libraries(engine PUBLIC
        tmpl8
        OpenMP::OpenMP_CXX
)

# ============================================================================
# COMPILER FLAGS
# ============================================================================

if(MSVC)
    target_compile_options(engine PRIVATE
            /W4 /EHsc /MP
            $<$<CONFIG:Release>:/O2 /Oi /Ot /arch:AVX2 /fp:fast /GS->
    )
endif()
