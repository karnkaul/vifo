project(${package_name}-lib VERSION ${build_version})

add_library(${PROJECT_NAME})
add_library(${package_name}::${package_name}-lib ALIAS ${PROJECT_NAME})

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)

target_link_libraries(${PROJECT_NAME} PUBLIC
  kcurl::kcurl
  klib::klib
  djson::djson
)

set(version_module public/build_version.cppm)
configure_file(${version_module}.in ${version_module} @ONLY)

file(GLOB_RECURSE modules LIST_DIRECTORIES false "public/*.cppm" "private/*.cppm")
file(GLOB_RECURSE sources LIST_DIRECTORIES false "src/*.cpp")

target_sources(${PROJECT_NAME} PUBLIC FILE_SET CXX_MODULES
  BASE_DIRS
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_BINARY_DIR}"

  FILES
  ${modules}
  "${CMAKE_CURRENT_BINARY_DIR}/${version_module}"
)

target_sources(${PROJECT_NAME} PRIVATE
  ${sources}
)
