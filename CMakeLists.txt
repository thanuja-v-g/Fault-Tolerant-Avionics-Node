cmake_minimum_required(VERSION 3.16)
project(fault_tolerant_avionics_node LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)
include(FetchContent)

# Unity unit-test framework (pinned version)
FetchContent_Declare(
  unity
  GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
  GIT_TAG        v2.6.0
)
FetchContent_MakeAvailable(unity)

# Portable core: protocol + node logic. No hardware access in here.
add_library(node_core STATIC
  src/protocol/crc16.c
  src/protocol/frame.c
  src/node/node_fsm.c
  src/node/node_app.c
)
target_include_directories(node_core PUBLIC src/protocol src/node src/hal)
target_compile_options(node_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)

# Host build: the node reads frames on stdin and writes replies on stdout
add_executable(node_host app/main_host.c src/hal/hal_host.c)
target_link_libraries(node_host PRIVATE node_core)
target_compile_options(node_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
set_target_properties(node_host PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# Unit tests
foreach(t test_crc16 test_frame test_node_fsm test_node_app)
  add_executable(${t} tests/${t}.c)
  target_link_libraries(${t} PRIVATE node_core unity)
  target_compile_options(${t} PRIVATE -Wall -Wextra)
  add_test(NAME ${t} COMMAND ${t})
endforeach()

# End-to-end: Python ground tool drives the host node and injects faults
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME ground_tool_scenarios
           COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/ground_tool.py
                   --exe $<TARGET_FILE:node_host>)
endif()
