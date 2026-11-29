add_executable(${PROJECT_NAME})

target_link_libraries(${PROJECT_NAME} PRIVATE
  ${PROJECT_NAME}::${PROJECT_NAME}-lib
  clap::clap
)

file(GLOB_RECURSE modules LIST_DIRECTORIES false "src/*.cppm")
file(GLOB_RECURSE sources LIST_DIRECTORIES false "src/*.cpp")

target_sources(${PROJECT_NAME} PRIVATE FILE_SET CXX_MODULES FILES
  ${modules}
)

target_sources(${PROJECT_NAME} PRIVATE
  ${sources}
)

message(STATUS "[${package_name}] setting up install")
include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME})
