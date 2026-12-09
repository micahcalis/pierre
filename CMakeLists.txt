cmake_minimum_required(VERSION 3.20)
project(MultiThreadingExcercise LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CheckIPOSupported)
include(FetchContent)
check_ipo_supported(RESULT LTO_SUPPORTED OUTPUT LTO_ERROR)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
foreach(OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${OUTPUTCONFIG} OUTPUTCONFIG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG} "${CMAKE_SOURCE_DIR}/bin")
endforeach()

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        master
)

FetchContent_MakeAvailable(glm)

add_library(tigr STATIC
    "${CMAKE_SOURCE_DIR}/vendor/Tigr/tigr.c"
)

target_compile_definitions(tigr PRIVATE TIGR_DO_NOT_PRESERVE_WINDOW_POSITION)

target_include_directories(tigr PUBLIC
    "${CMAKE_SOURCE_DIR}/vendor/Tigr"
)

target_link_libraries(tigr PUBLIC opengl32 gdi32)

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(Pierre ${PROJECT_SOURCES})

target_include_directories(Pierre PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/vendor"
)

if(LTO_SUPPORTED AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set_property(TARGET Pierre PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

target_link_libraries(Pierre PRIVATE tigr
  glm::glm)
