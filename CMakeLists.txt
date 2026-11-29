cmake_minimum_required(VERSION 4.4)

if (CMAKE_VERSION VERSION_LESS "4.5.0")
  set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
  set(CMAKE_CXX_MODULE_STD ON)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_DEBUG_POSTFIX "-d")

include(version.cmake)

project(${package_name} VERSION ${build_version})

option(VIFO_BUILD_CLI "Build vifo CLI" ${PROJECT_IS_TOP_LEVEL})
option(VIFO_BUILD_TOOLS "Build vifo tools" ${PROJECT_IS_TOP_LEVEL})

add_subdirectory(ext)
add_subdirectory(lib)

if(VIFO_BUILD_CLI)
  add_subdirectory(cli)
endif()

if (VIFO_BUILD_TOOLS)
  add_subdirectory(tools)
endif()
