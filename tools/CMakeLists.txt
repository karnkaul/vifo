function(add_tool NAME SOURCE)
  add_executable(${NAME})
  target_link_libraries(${NAME} PRIVATE
    clap::clap
    vifo::vifo-lib
  )
  target_sources(${NAME} PRIVATE ${SOURCE})
endfunction()

add_tool(mirror-tree mirror_tree.cpp)
add_tool(vifo-reformat reformat.cpp)

message(STATUS "[vifo-reformat] setting up install")
include(GNUInstallDirs)
install(TARGETS vifo-reformat)
