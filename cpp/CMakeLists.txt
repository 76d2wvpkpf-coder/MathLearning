cmake_minimum_required(VERSION 3.21)
project(MathLearning VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
if(MSVC)
  add_compile_options(/utf-8)
endif()

# nas versões finais, otimizar na ligação e deitar fora o código que ninguém usa (programa bem menor)
set(CMAKE_POLICY_DEFAULT_CMP0069 NEW)
include(CheckIPOSupported)
check_ipo_supported(RESULT ML_IPO LANGUAGES CXX)
if(ML_IPO)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()
if(NOT MSVC)
  add_compile_options($<$<CONFIG:Release>:-ffunction-sections> $<$<CONFIG:Release>:-fdata-sections>)
  if(APPLE)
    add_link_options($<$<CONFIG:Release>:LINKER:-dead_strip,-x>)
  else()
    add_link_options($<$<CONFIG:Release>:LINKER:--gc-sections,-s>)
  endif()
endif()

option(ML_BUILD_APP "Compilar a interface (precisa de Qt 6)" ON)

# ---- core: matemática e lógica em C++ puro, sem Qt ----
add_library(mlcore STATIC
  core/src/expr.cpp
  core/src/combinatorics.cpp
  core/src/boolean.cpp
  core/src/statistics.cpp
  core/src/lang.cpp
  core/src/quiz/quiz.cpp
  core/src/quiz/functions.cpp
  core/src/quiz/numbers.cpp
  core/src/quiz/algebra.cpp
  core/src/quiz/discrete.cpp
  core/src/quiz/programming.cpp
  core/src/example/example.cpp
  core/src/example/functions.cpp
  core/src/example/numbers.cpp
  core/src/example/algebra.cpp
  core/src/example/discrete.cpp
  core/src/example/programming.cpp
  core/src/cas/algebra.cpp
  core/src/cas/parse.cpp
  core/src/cas/write.cpp
  core/src/cas/derive.cpp
  core/src/cas/solve.cpp
  core/src/cas/ops.cpp
  core/src/cas/complex.cpp
  core/src/cas/calculate.cpp
  core/src/cas/tools.cpp
  core/src/lab.cpp
  core/src/inverse.cpp
  core/src/mathedit.cpp
  core/src/plaintext.cpp
  core/src/speech.cpp
  core/src/analysis.cpp
  core/src/material.cpp
  core/src/material_topics.cpp)
target_include_directories(mlcore PUBLIC core/include)

enable_testing()
add_executable(test_core tests/test_core.cpp)
target_link_libraries(test_core PRIVATE mlcore)
add_test(NAME core COMMAND test_core)

if(ML_BUILD_APP)
  add_subdirectory(ui)
endif()
