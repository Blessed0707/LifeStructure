cmake_minimum_required(VERSION 3.10)
project(LifeStructure)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Writes build/compile_commands.json: the exact compiler command for every file.
# Editors read it to resolve includes, so IntelliSense matches the real build
# instead of guessing at header locations.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# ============================================================
# NEW: Pull in SQLiteCpp for database storage
# ============================================================
# 3.4.0 rather than 3.3.1: the older headers use uint32_t without including
# <cstdint>. libc++ on macOS happens to pull it in anyway, so the build is
# fine here, but libstdc++ 13 stopped doing that and every Linux build failed
# with "'uint32_t' does not name a type". 3.4.0 adds the include.
FetchContent_Declare(
    SQLiteCpp
    GIT_REPOSITORY https://github.com/SRombauts/SQLiteCpp.git
    GIT_TAG 3.4.0
)

# SQLiteCpp lints itself with a bundled copy of cpplint.py on every build.
# That script imports sre_compile, which was removed in Python 3.13, so on any
# machine with a current Python the dependency fails to build for a reason
# that has nothing to do with this project. We are not editing SQLiteCpp, so
# its style checks are not ours to run.
set(SQLITECPP_RUN_CPPLINT OFF CACHE BOOL "" FORCE)
set(SQLITECPP_RUN_CPPCHECK OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SQLiteCpp)


# ============================================================
# Pull in GLFW and Dear ImGui as dependencies
# ============================================================

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.0
)
FetchContent_MakeAvailable(imgui)

# ============================================================
# NEW: ImGui has no CMakeLists.txt of its own, so we build it
# ourselves as a small static library, including the GLFW +
# OpenGL3 backend files that live in ImGui's backends/ folder.
# ============================================================
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

# SYSTEM marks these as third-party headers, so the warnings we switch on below
# apply to our code and not to ImGui's.
target_include_directories(imgui SYSTEM PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui PUBLIC glfw)

# ImGui zeroes some of its own non-trivial types with memset by design. That is
# ImGui's business, not a bug in this project, so the warning is silenced on
# ImGui's own target only.
if (NOT MSVC)
    target_compile_options(imgui PRIVATE -Wno-nontrivial-memcall)
endif()

# NEW: macOS/system OpenGL, needed by the OpenGL3 backend above
find_package(OpenGL REQUIRED)

# ============================================================
# Settings shared by both executables
#
# An INTERFACE library builds nothing itself -- it is the CMake way to say
# "these include paths and these flags, reused by whoever links me", so the
# list does not have to be kept in step in two places.
# ============================================================
add_library(lifestructure_common INTERFACE)

target_include_directories(lifestructure_common INTERFACE
    src
    src/Core
    src/Entries
    src/TerminalUI
    src/Containers
    src/Utils
    src/Gui
    src/storage
    includes
)

# Warnings are on because the compiler finds a class of bug for free that is
# otherwise found by reading carefully: -Wreturn-type catches a function that
# forgets to return, -Wsign-compare catches comparing an int against an
# unsigned size(). Both of those were real bugs in this project.
if (MSVC)
    target_compile_options(lifestructure_common INTERFACE /W4)
else()
    target_compile_options(lifestructure_common INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Apple deprecated OpenGL in macOS 10.14 in favour of Metal, but ImGui's
# renderer still uses it. The API works fine; this just stops every GL call
# from reporting a deprecation we cannot act on.
if (APPLE)
    target_compile_definitions(lifestructure_common INTERFACE GL_SILENCE_DEPRECATION)
endif()

target_link_libraries(lifestructure_common INTERFACE imgui OpenGL::GL SQLiteCpp)

# ============================================================
# Executables
#
# Note these globs are evaluated when CMake configures, NOT when it builds, so
# adding a new .cpp means re-running cmake before it is compiled.
# ============================================================
file(GLOB_RECURSE SOURCE "src/*.cpp")
file(GLOB_RECURSE TESTS "tests/*.cpp")

# The app.
add_executable(LifeStructure ${SOURCE})
target_link_libraries(LifeStructure PRIVATE lifestructure_common)

# The checks, plus the app. Same sources minus main.cpp, because tests/ brings
# its own main().
set(TEST_APP_SOURCES ${SOURCE})
list(REMOVE_ITEM TEST_APP_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_executable(TestSuite ${TEST_APP_SOURCES} ${TESTS})
target_link_libraries(TestSuite PRIVATE lifestructure_common)

# Copy assets folder into the build directory so relative paths resolve correctly
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})