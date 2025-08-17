cmake_minimum_required(VERSION 3.16)
project(HftSocketServer VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags for high performance
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native -mtune=native")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -DDEBUG -Wall -Wextra")

# Additional optimization flags for HFT
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ffast-math -funroll-loops -fomit-frame-pointer")

# Platform-specific optimizations
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mavx2 -mfma -msse4.2")
endif()

# Find required packages
find_package(Threads REQUIRED)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/SocketServer.cpp
    src/main.cpp
    src/test_client.cpp
)

# Header files
set(HEADERS
    include/IService.h
    include/Singleton.h
    include/HighPrecisionTimer.h
    include/Message.h
    include/LockFreeQueue.h
    include/LockFreeStats.h
    include/CpuAffinity.h
    include/MemoryPool.h
    include/SimdProcessor.h
    include/AdvancedSimdProcessor.h
    include/ZeroCopyBuffer.h
    include/SocketServer.h
)

# Create executables
add_executable(hft_server src/SocketServer.cpp src/main.cpp ${HEADERS})
add_executable(test_client src/test_client.cpp ${HEADERS})

# Link libraries
target_link_libraries(hft_server 
    Threads::Threads
    rt  # For high-resolution timing
)

target_link_libraries(test_client 
    Threads::Threads
    rt  # For high-resolution timing
)

# Set target properties
set_target_properties(hft_server PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

set_target_properties(test_client PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Compiler-specific flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(hft_server PRIVATE
        -Wall
        -Wextra
        -fno-strict-aliasing
    )
    
    target_compile_options(test_client PRIVATE
        -Wall
        -Wextra
        -fno-strict-aliasing
    )
endif()

# Install targets
install(TARGETS hft_server test_client
    RUNTIME DESTINATION bin
)

# Print configuration info
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ flags: ${CMAKE_CXX_FLAGS}")
message(STATUS "Target: HFT Socket Server with < 10μs latency") 