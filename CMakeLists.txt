cmake_minimum_required(VERSION 3.23)
project(SLC_Test CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GSL REQUIRED)
find_package(slcompute REQUIRED)



set(test_headers
        include/slcompute_base.h
        include/Utilities.h
        include/Test_Driver.h
        include/Test.h

        include/Functionality_Tests.h
)

set(test_sources
        src/main.cpp

        src/Utilities.cpp
        src/Test_Driver.cpp
        src/Test.cpp

        src/Functionality_Tests.cpp
        src/Complex_Tests.cpp
        include/Complex_Tests.h
)

add_executable(SLC_Test ${test_headers} ${test_sources})
include_directories(SLC_Test "include")

target_link_libraries(SLC_Test PRIVATE GSL::gsl slcompute::slcompute)
