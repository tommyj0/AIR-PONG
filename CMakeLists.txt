cmake_minimum_required(VERSION 3.15)

project(raycaster LANGUAGES C)

# set(CMAKE_C_COMPILER "riscv64-unknown-elf-gcc")
# set(CMAKE_ASM_COMPILER "riscv64-unknown-elf-gcc")

# --------------------------------------------------------------------
# Configuration
# --------------------------------------------------------------------
set(CMAKE_C_STANDARD 99)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type: Debug / Release
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# --------------------------------------------------------------------
# Directories
# --------------------------------------------------------------------
# Source and include directories
set(SRC_DIR ${CMAKE_SOURCE_DIR}/src)
set(INCLUDE_DIR ${CMAKE_SOURCE_DIR}/include)
set(CSFML_DIR ${CMAKE_SOURCE_DIR}/ext/CSFML)

# Collect all .c or .cpp files automatically
file(GLOB_RECURSE SOURCES 
    # ${CMAKE_SOURCE_DIR}/utils/crt0.s
    ${SRC_DIR}/*.c 
    )

include_directories(
    ${INCLUDE_DIR}
    ${CSFML_DIR}/include
    )

# --------------------------------------------------------------------
# External Libraries
# --------------------------------------------------------------------
# link_directories(${CSFML_DIR}/build/lib)

# # Example manual linking:
# set(CMAKE_PREFIX_PATH "${CSFML_DIR}/build")
set(LIBS m csfml-graphics csfml-window csfml-system csfml-audio)

add_subdirectory(ext/CSFML)

# --------------------------------------------------------------------
# Targets
# --------------------------------------------------------------------
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries (add or remove as needed)
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        ${LIBS}
)


# Optional: specify include directories per target
target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${INCLUDE_DIR}
)

# --------------------------------------------------------------------
# Compiler Flags
# --------------------------------------------------------------------

target_compile_options(${PROJECT_NAME} PRIVATE
    -g 
    -Wall
    -Wextra
    -O2
    #-DNORMALUNIX -DLINUX # -DUSEASM 
)
# --------------------------------------------------------------------
# Linker Flags
# --------------------------------------------------------------------
# Add custom linker flags if needed

target_link_options(${PROJECT_NAME} PRIVATE

)
# --------------------------------------------------------------------
# Installation (optional)
# --------------------------------------------------------------------
# install(TARGETS ${PROJECT_NAME} DESTINATION bin)
# install(DIRECTORY ${INCLUDE_DIR}/ DESTINATION include)
