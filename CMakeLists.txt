cmake_minimum_required(VERSION 3.16)
project(pmxconv VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB CORE_SRC CONFIGURE_DEPENDS src/core/*.cpp)
add_library(pmxcore STATIC ${CORE_SRC} src/app/convert.cpp)
target_include_directories(pmxcore PUBLIC src/core src/core/formats)

if(MSVC)
  target_compile_options(pmxcore PRIVATE /W3 /utf-8 /EHsc)
  target_compile_definitions(pmxcore PUBLIC _CRT_SECURE_NO_WARNINGS NOMINMAX)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # static CRT
else()
  target_compile_options(pmxcore PRIVATE -Wall -Wno-sign-compare -Wno-unused-variable -Wno-unused-but-set-variable)
endif()

add_executable(pmxconv-cli src/app/cli_main.cpp)
target_link_libraries(pmxconv-cli PRIVATE pmxcore)

if(WIN32)
  target_compile_definitions(pmxcore PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
  target_sources(pmxconv-cli PRIVATE res/pmxconv.rc)
  target_link_libraries(pmxconv-cli PRIVATE shell32)

  add_executable(pmxconv WIN32 src/gui/gui_main.cpp src/gui/gfx.cpp src/gui/theme.cpp res/pmxconv.rc)
  target_link_libraries(pmxconv PRIVATE pmxcore ole32 shell32 comdlg32 dwmapi uxtheme gdi32 user32 advapi32 uuid)
  if(MINGW)
    target_link_options(pmxconv PRIVATE -municode -static -static-libgcc -static-libstdc++)
    target_link_options(pmxconv-cli PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  if(MSVC)
    # the .rc embeds our own manifest
    target_link_options(pmxconv PRIVATE /MANIFEST:NO)
    target_link_options(pmxconv-cli PRIVATE /MANIFEST:NO)
  endif()
  add_custom_command(TARGET pmxconv POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/data/lang.ini $<TARGET_FILE_DIR:pmxconv>/lang.ini)
endif()

enable_testing()
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME roundtrip COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_tests.py $<TARGET_FILE:pmxconv-cli>)
endif()
