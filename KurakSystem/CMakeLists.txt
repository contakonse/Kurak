cmake_minimum_required(VERSION 3.16)
project(KurakSystem)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Find required packages
find_package(PkgConfig REQUIRED)

# Include directories
include_directories(src)
include_directories(include)

# Source files
set(SOURCES
    src/ProcessManager.cpp
    src/SteamLauncher.cpp
    src/EnvironmentManager.cpp
    src/SystemHooks.cpp
    src/Logger.cpp
    src/RegistryManager.cpp
)

# Header files
set(HEADERS
    include/ProcessManager.h
    include/SteamLauncher.h
    include/EnvironmentManager.h
    include/SystemHooks.h
    include/Logger.h
    include/RegistryManager.h
    include/Common.h
)

# Create shared library
add_library(KurakSystem SHARED ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(KurakSystem
    kernel32
    user32
    advapi32
    psapi
    shell32
    ole32
    oleaut32
    uuid
)

# Compiler-specific options
if(MSVC)
    target_compile_options(KurakSystem PRIVATE /W4)
    target_compile_definitions(KurakSystem PRIVATE 
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        UNICODE
        _UNICODE
    )
else()
    target_compile_options(KurakSystem PRIVATE -Wall -Wextra -pedantic)
endif()

# Export symbols
target_compile_definitions(KurakSystem PRIVATE KURAK_SYSTEM_EXPORTS)

# Set output name
set_target_properties(KurakSystem PROPERTIES
    OUTPUT_NAME "KurakSystem"
    VERSION "1.0.0"
    SOVERSION "1"
)

# Install targets
install(TARGETS KurakSystem
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${HEADERS} DESTINATION include/KurakSystem)
