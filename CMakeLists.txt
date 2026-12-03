cmake_minimum_required(VERSION 3.20)

project(CurrencyFifoLifo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Расчётное ядро
add_library(currency_core
    cpp/src/portfolio_calculator.cpp
    cpp/src/file_manager.cpp
)

target_include_directories(currency_core PUBLIC cpp/include)

# Основная программа
add_executable(converter cpp/src/main.cpp)
target_link_libraries(converter PRIVATE currency_core)

# Подключение Google Test
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(googletest)

# Подключение тестирования
enable_testing()

# Исполняемый файл тестов
add_executable(currency_tests
    cpp/tests/portfolio_calculator_test.cpp
    cpp/tests/file_manager_test.cpp
)

target_link_libraries(currency_tests PRIVATE
    currency_core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(currency_tests)