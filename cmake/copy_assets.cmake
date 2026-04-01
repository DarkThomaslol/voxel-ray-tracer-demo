# ============================================================================
# copy_assests.cmake - Reusable function to copy assets to build output
# ============================================================================

function(copy_assets_to_output target)
    add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:${target}>/assets
            COMMENT "Copying assets to ${target} output directory"
    )
endfunction()

# THANK YOU NIEK