cmake_minimum_required(VERSION 3.16)
project(SmartCampusAssistant CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug)
endif()

if(MSVC)
  add_compile_options(/W3 /utf-8)
else()
  add_compile_options(-Wall -Wextra)
endif()

# The program: ./campus  (campus.exe on Windows)
add_executable(campus main.cpp)

# The seven test programs, run together with:  ctest --output-on-failure
enable_testing()
foreach(t custom_ds student_sorting undo_service search_hash bst graph huffman database)
  add_executable(test_${t} test_${t}.cpp)
  add_test(NAME ${t} COMMAND test_${t})
endforeach()

# Visual Studio ("Open a local folder") starts the menu program with F5.
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT campus)
