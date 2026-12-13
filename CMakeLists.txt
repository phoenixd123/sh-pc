cmake_minimum_required(VERSION 3.20)
project(shpc C)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(PORT_AUTHOR "phoenixd123" CACHE STRING "Name shown in the launcher's footer")
set(PORT_VERSION "0.1.0" CACHE STRING "Version shown on the Updates screen and compared with the release tag")

# The font atlas is .incbin'd, so it has to be there when main.c is compiled.
file(SHA1 ${CMAKE_SOURCE_DIR}/assets/font.bmp FONT_SHA1)

find_package(SDL2 REQUIRED)

add_executable(sh-pc src/main.c src/games.c src/ini.c)
target_include_directories(sh-pc PRIVATE src)
target_compile_definitions(sh-pc PRIVATE
  SDL_MAIN_HANDLED
  PORT_AUTHOR="${PORT_AUTHOR}"
  PORT_VERSION="${PORT_VERSION}"
  "SRC_DIR=\"${CMAKE_SOURCE_DIR}\"")
target_compile_options(sh-pc PRIVATE -Wno-macro-redefined)
set_source_files_properties(src/main.c PROPERTIES OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/assets/font.bmp)

if(WIN32)
  # A Windows program, not a console: the log is a file (SHPC_LOG=1).
  target_link_options(sh-pc PRIVATE -Wl,--subsystem,windows)
  target_link_libraries(sh-pc PRIVATE SDL2::SDL2 shell32 ole32 uuid comdlg32)
else()
  target_link_libraries(sh-pc PRIVATE SDL2::SDL2 m)
endif()
