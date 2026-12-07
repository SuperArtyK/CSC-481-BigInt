if(NOT DEFINED PROGRAM OR NOT DEFINED EXPECT_DIAGNOSTICS)
    message(FATAL_ERROR "PROGRAM and EXPECT_DIAGNOSTICS are required")
endif()

execute_process(
    COMMAND "${PROGRAM}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "Core diagnostic probe failed (${result}):\n${stdout}\n${stderr}")
endif()
if(NOT "${stderr}" STREQUAL "")
    message(FATAL_ERROR "Unexpected diagnostic stderr:\n${stderr}")
endif()

if(EXPECT_DIAGNOSTICS)
    foreach(marker IN ITEMS
        "[DEBUG]"
        "bigint_construction.cpp"
        "Constructing from std::string_view"
        "bigint_accessors.hpp"
        "Setting negative to"
        "Core diagnostic consumer: main"
        "Core diagnostic consumer: peer"
    )
        string(FIND "${stdout}" "${marker}" position)
        if(position EQUAL -1)
            message(FATAL_ERROR "Missing diagnostic marker '${marker}':\n${stdout}")
        endif()
    endforeach()
elseif(NOT "${stdout}" STREQUAL "")
    message(FATAL_ERROR "Diagnostics should be disabled:\n${stdout}")
endif()
