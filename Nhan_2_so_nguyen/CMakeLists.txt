cmake_minimum_required(VERSION 3.16)
project(Project_Algorithm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)   # đo thời gian phải build Release (-O2/-O3)
endif()
if(MSVC)
  add_compile_options(/utf-8)   # mã nguồn UTF-8 (có chữ tiếng Việt)
else()
  add_compile_options(-Wall -Wextra)
endif()

# ---- Thư viện nhân số nguyên lớn (thành viên 1 + 2) ----
add_library(big_integer
  src/big_integer/classical.cpp
  src/big_integer/karatsuba.cpp)
target_include_directories(big_integer PUBLIC src/big_integer)

# Chương trình chạy theo định dạng SPOJ MUL
add_executable(main main.cpp)
target_link_libraries(main PRIVATE big_integer)

# Kiểm thử: đọc các tệp trong data/ và so với đáp án
add_executable(test_integer tests/test_integer.cpp)
target_link_libraries(test_integer PRIVATE big_integer)
target_compile_definitions(test_integer PRIVATE DATA_DIR="${CMAKE_SOURCE_DIR}/data")

# Đo thời gian
add_executable(benchmark_integer benchmark/benchmark_integer.cpp)
target_link_libraries(benchmark_integer PRIVATE big_integer)

enable_testing()
add_test(NAME integer_correctness COMMAND test_integer ${CMAKE_SOURCE_DIR}/data)

# make run_tests  : sinh dữ liệu rồi chạy kiểm thử
add_custom_target(run_tests
  COMMAND python3 ${CMAKE_SOURCE_DIR}/data/gen_tests.py
  COMMAND test_integer ${CMAKE_SOURCE_DIR}/data
  DEPENDS test_integer
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

# make run_benchmark : đo (scale, cutoff, crossover) rồi vẽ đồ thị
add_custom_target(run_benchmark
  COMMAND benchmark_integer scale ${CMAKE_SOURCE_DIR}/data ${CMAKE_SOURCE_DIR}/results/integer_results.csv
  COMMAND benchmark_integer cutoff ${CMAKE_SOURCE_DIR}/results/cutoff_results.csv
  COMMAND benchmark_integer crossover ${CMAKE_SOURCE_DIR}/results/crossover_results.csv
  COMMAND python3 ${CMAKE_SOURCE_DIR}/benchmark/plot_integer.py
  DEPENDS benchmark_integer
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

# Thành viên 3 (nhân ma trận) bổ sung thêm thư viện matrix/ và các target tương ứng ở đây.
