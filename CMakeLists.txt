cmake_minimum_required(VERSION 3.15)

project(WatchTime CXX)

# MSVC 使用 UTF-8 读取源文件，并避免 Windows min/max 宏与 std::min/std::max 冲突。
if (MSVC)
    add_compile_options(/utf-8)
    add_compile_definitions(NOMINMAX)
endif()

include(CheckIncludeFileCXX)

check_include_file_cxx(any HAS_ANY)
check_include_file_cxx(string_view HAS_STRING_VIEW)
check_include_file_cxx(coroutine HAS_COROUTINE)


# ===============================
# C++ Standard
# ===============================

if (NOT "${CMAKE_CXX_STANDARD}" STREQUAL "")

elseif (HAS_ANY AND HAS_STRING_VIEW AND HAS_COROUTINE)
    set(CMAKE_CXX_STANDARD 20)

elseif (HAS_ANY AND HAS_STRING_VIEW)
    set(CMAKE_CXX_STANDARD 17)

else()
    set(CMAKE_CXX_STANDARD 14)

endif()


set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# ===============================
# Executable
# ===============================

add_executable(${PROJECT_NAME}
    main.cc
)
# The C++ server is a background child process of the Tauri desktop app.
# Hide its console window in the Windows packaged application.
if (WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
endif()


# ===============================
# Drogon
# ===============================

find_package(Drogon CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME}
    PRIVATE
    Drogon::Drogon
)


# ===============================
# C++ version check
# ===============================

if (CMAKE_CXX_STANDARD LESS 17)

    message(FATAL_ERROR "C++17 or higher is required")

elseif (CMAKE_CXX_STANDARD LESS 20)

    message(STATUS "use c++17")

else()

    message(STATUS "use c++20")

endif()


# ===============================
# Source files
# ===============================

aux_source_directory(controllers CTL_SRC)
aux_source_directory(filters FILTER_SRC)
aux_source_directory(plugins PLUGIN_SRC)
aux_source_directory(models MODEL_SRC)


target_include_directories(${PROJECT_NAME}
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/models
)


target_sources(${PROJECT_NAME}
    PRIVATE

    ${SRC_DIR}
    ${CTL_SRC}
    ${FILTER_SRC}
    ${PLUGIN_SRC}
    ${MODEL_SRC}
)


# ===============================
# Tests
# ===============================

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test/CMakeLists.txt")
    add_subdirectory(test)
endif()