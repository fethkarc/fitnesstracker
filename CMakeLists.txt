cmake_minimum_required(VERSION 3.16)
project(FitTrack VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(FITTRACK_BUILD_TESTS "Birim testlerini derle" ON)

if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -pedantic)
endif()

# Çekirdek kütüphane (UI'dan bağımsız, test edilebilir)
add_library(fittrack_core
  src/date_utils.cpp
  src/calculator.cpp
  src/database.cpp
  src/storage.cpp
  src/tracker.cpp
  src/planner.cpp)
target_include_directories(fittrack_core PUBLIC include)

# Komut satırı uygulaması
add_executable(fittrack src/main.cpp src/cli.cpp)
target_link_libraries(fittrack PRIVATE fittrack_core)

if(FITTRACK_BUILD_TESTS)
  enable_testing()
  add_executable(fittrack_tests tests/test_main.cpp)
  target_link_libraries(fittrack_tests PRIVATE fittrack_core)
  add_test(NAME fittrack_tests COMMAND fittrack_tests)
endif()
