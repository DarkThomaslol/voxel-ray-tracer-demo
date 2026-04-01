cmake_minimum_required(VERSION 3.20)
project(voxpopuli LANGUAGES CXX)

# Set C++ standard globally
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set output directories to match Visual Studio layout
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/x64")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/x64/Debug")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/x64/Release")

# Enable IDE folder structure
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(cmake/copy_assets.cmake)
include(cmake/create_app.cmake)

find_package(OpenMP REQUIRED)

# ============================================================================
# ADD SUBDIRECTORIES
# ============================================================================

add_subdirectory(tmpl8)
add_subdirectory(engine)
add_subdirectory(apps/demo)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PROPERTY VS_STARTUP_PROJECT demo)

enable_testing()
add_subdirectory(tests)