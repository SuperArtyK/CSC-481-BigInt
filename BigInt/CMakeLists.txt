# Generated once. You may edit this CMakeLists.txt freely.
# src/ is inherited (except from the main project); private/ is executable-only.
# tests/ files build into a separate GoogleTest executable, never the playground.

add_library(BigInt_sources INTERFACE)

option(BIGINT_ENABLE_DIAGNOSTICS
    "Enable BigInt diagnostic output" 
    OFF
)

if (BIGINT_ENABLE_DIAGNOSTICS)
    target_compile_definitions(BigInt_sources INTERFACE DEBUGMODE=1)
endif ()

target_include_directories(BigInt_sources INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

file(GLOB_RECURSE _module_public CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx"
)
target_sources(BigInt_sources INTERFACE ${_module_public})

file(GLOB_RECURSE _module_private CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/private/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/private/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/private/*.cxx"
)
add_executable(BigInt main.cpp ${_module_private})
target_link_libraries(BigInt PRIVATE BigInt_sources)

if(BUILD_TESTING)
    add_module_tests(BigInt BigInt_sources)

    # Utility-only tests deliberately exercise both modes independently.
    function(add_bigint_diagnostic_tests mode debugmode)
        set(test_target "BigInt_diagnostics_${mode}_tests")
        add_executable(${test_target}
            "diagnostic_tests/test_debug_output_${mode}.cpp"
        )
        target_include_directories(${test_target} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
        )
        target_compile_definitions(${test_target} PRIVATE DEBUGMODE=${debugmode})
        target_link_libraries(${test_target} PRIVATE GTest::gtest_main)
        gtest_discover_tests(${test_target}
            TEST_PREFIX "BigInt."
            PROPERTIES LABELS "BigInt" TIMEOUT 60
        )
    endfunction()

    add_bigint_diagnostic_tests(disabled 0)
    add_bigint_diagnostic_tests(enabled 1)
endif()
