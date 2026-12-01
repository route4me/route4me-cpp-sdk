add_library(route4me STATIC route4me.cpp)
target_include_directories(route4me PUBLIC "${CPPROUTE4ME_SOURCE_DIR}/include")
target_link_libraries(route4me PUBLIC CURL::libcurl JsonCpp::JsonCpp)
set_target_properties(route4me PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CPPROUTE4ME_BINARY_DIR}/lib"
)
