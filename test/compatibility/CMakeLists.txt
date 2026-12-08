set(ROUTE4ME_COMPATIBILITY_INCLUDE_DIR "" CACHE PATH
    "Public SDK include directory from master e6dabfec69fd780da0fba9938903788dc14784ee")
if(NOT ROUTE4ME_COMPATIBILITY_INCLUDE_DIR)
    return()
endif()

file(REAL_PATH "${ROUTE4ME_COMPATIBILITY_INCLUDE_DIR}" compatibility_include)
file(REAL_PATH "${CPPROUTE4ME_SOURCE_DIR}/include" current_include)
if(compatibility_include STREQUAL current_include)
    message(FATAL_ERROR "The compatibility consumer must use the pinned old headers, not the current include directory")
endif()
file(SHA256 "${compatibility_include}/route4me.h" compatibility_header_sha256)
if(NOT compatibility_header_sha256 STREQUAL "fc407068069e7dc2458edcf48d3605911112f91920f283296db42c0aacd7889c")
    message(FATAL_ERROR "The compatibility header does not match public master e6dabfec69fd780da0fba9938903788dc14784ee")
endif()
get_target_property(sdk_type route4me TYPE)
if(NOT sdk_type STREQUAL "STATIC_LIBRARY")
    message(FATAL_ERROR "The compatibility transport requires the SDK's supported static library target")
endif()

# This object target never links route4me: its current include directory must
# not propagate into the old consumer's compilation. JsonCpp stays the same
# dependency on both sides of the SDK's public Json::Value interface.
add_library(PreQueryFixConsumer OBJECT ExistingConsumer.cpp)
target_include_directories(PreQueryFixConsumer PRIVATE "${compatibility_include}")
target_link_libraries(PreQueryFixConsumer PRIVATE JsonCpp::JsonCpp)

add_executable(ExistingConsumerCompatibilityTest
    $<TARGET_OBJECTS:PreQueryFixConsumer> OfflineTransport.cpp)
target_link_libraries(ExistingConsumerCompatibilityTest PRIVATE route4me)
target_link_options(ExistingConsumerCompatibilityTest PRIVATE "${curl_wrap_flags}")
add_test(NAME ExistingConsumerCompatibilityTest COMMAND ExistingConsumerCompatibilityTest)
set_tests_properties(ExistingConsumerCompatibilityTest PROPERTIES LABELS "offline;compatibility")

# Exercise the opt-in warning on the current public header without linking or running a client.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
foreach(method IN ITEMS get_vehicles_paginated_v5 get_vehicles_paginated_legacy)
    try_compile(compiles
        SOURCE_FROM_CONTENT pagination.cpp
            "#include <route4me.h>\nint read_page(CRoute4Me& sdk) { return sdk.${method}(); }"
        CMAKE_FLAGS "-DINCLUDE_DIRECTORIES:STRING=${current_include}"
        COMPILE_DEFINITIONS -DROUTE4ME_WARN_LEGACY_ENDPOINTS=1 -Werror=deprecated-declarations
        LINK_LIBRARIES JsonCpp::JsonCpp
        NO_CACHE OUTPUT_VARIABLE diagnostic)
    if(method STREQUAL "get_vehicles_paginated_v5")
        if(NOT compiles)
            message(FATAL_ERROR "The v5 pagination call must compile with legacy warnings enabled.\n${diagnostic}")
        endif()
    elseif(compiles OR NOT diagnostic MATCHES "error:[^\n]*get_vehicles_paginated_legacy[^\n]*deprecated[^\n]*2027-04-01")
        message(FATAL_ERROR "Expected a dated deprecation error for the legacy pagination call.\n${diagnostic}")
    endif()
endforeach()
