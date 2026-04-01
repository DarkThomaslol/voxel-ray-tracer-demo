# ============================================================================
# Unit Tests
# ============================================================================

set(UNIT_TESTS_SOURCES
    test_algorithm.cpp
)

add_executable(unit_tests ${UNIT_TESTS_SOURCES})

target_link_libraries(unit_tests PRIVATE
    tmpl8
    OpenMP::OpenMP_CXX
)

set_target_properties(unit_tests PROPERTIES
    FOLDER "Tests"
)

add_test(NAME unit_tests COMMAND unit_tests)