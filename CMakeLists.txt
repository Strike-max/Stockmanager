cmake_minimum_required(VERSION 3.20)
project(StockManager C)
set(CMAKE_C_STANDARD 11)
find_package(SQLite3 REQUIRED)

add_executable(test_products tests/test_products.c src/database/database.c
    src/categories/categories.c src/products/products.c)
target_include_directories(test_products PRIVATE include)
target_link_libraries(test_products PRIVATE SQLite::SQLite3)

enable_testing()
add_test(NAME products COMMAND test_products WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
