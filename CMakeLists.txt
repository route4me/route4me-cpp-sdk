cmake_minimum_required(VERSION 4.5.1)
project(CPPROUTE4ME VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CURL 8.23.0 REQUIRED)
find_package(jsoncpp 1.9.8 CONFIG REQUIRED)

add_subdirectory(src)
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
option(ROUTE4ME_BUILD_EXAMPLES "Build Route4Me API examples" ${PROJECT_IS_TOP_LEVEL})
if(ROUTE4ME_BUILD_EXAMPLES OR BUILD_TESTING)
    add_subdirectory(test)
endif()
