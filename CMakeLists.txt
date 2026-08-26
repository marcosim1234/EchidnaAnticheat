cmake_minimum_required(VERSION 3.15)
project(EchidnaAnticheat CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    main.cpp
    src/*.cpp
    src/detections/*.cpp
)

file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
    include/echidna/*.h
)

add_executable(EchidnaAnticheat ${SOURCES} ${HEADERS})

target_link_libraries(EchidnaAnticheat PRIVATE ws2_32 advapi32 iphlpapi)

if(MSVC)
    target_compile_options(EchidnaAnticheat PRIVATE /W4 /EHsc /utf-8)
else()
    target_compile_options(EchidnaAnticheat PRIVATE -Wall -Wextra -pedantic)
endif()
