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

add_executable(test_suppliers tests/test_suppliers.c src/database/database.c
    src/suppliers/suppliers.c)
target_include_directories(test_suppliers PRIVATE include)
target_link_libraries(test_suppliers PRIVATE SQLite::SQLite3)
add_test(NAME suppliers COMMAND test_suppliers WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
add_executable(test_auth tests/test_auth.c src/database/database.c
    src/auth/auth.c src/auth/permissions.c)
target_include_directories(test_auth PRIVATE include)
target_link_libraries(test_auth PRIVATE SQLite::SQLite3 PkgConfig::SODIUM)
add_test(NAME auth COMMAND test_auth WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_sales tests/test_sales.c src/database/database.c
    src/sales/sales.c src/inventory/inventory.c src/products/products.c
    src/auth/permissions.c)
target_include_directories(test_sales PRIVATE include)
target_link_libraries(test_sales PRIVATE SQLite::SQLite3)
add_test(NAME sales COMMAND test_sales WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
