cmake_minimum_required(VERSION 3.23)
project(backend-service LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED)
find_package(Threads REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(PostgreSQL REQUIRED)

add_executable(backend-service
    main.cpp
    src/data_base_pool.cpp
    src/errors.cpp
    src/validation.cpp
    src/product_routes.cpp
    src/csv_parser.cpp
    src/inventory_write.cpp
    src/import_routes.cpp
    src/operations_routes.cpp
    src/server.cpp
)

target_include_directories(backend-service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(backend-service PRIVATE
    Threads::Threads
    Boost::boost
    nlohmann_json::nlohmann_json
    PostgreSQL::PostgreSQL
)
include(CTest)
if(BUILD_TESTING)
    add_executable(validation-test tests/validation_test.cpp src/validation.cpp)
    target_include_directories(validation-test PRIVATE include)
    target_link_libraries(validation-test PRIVATE nlohmann_json::nlohmann_json)
    add_test(NAME validation COMMAND validation-test)
    add_executable(csv-test tests/csv_test.cpp src/csv_parser.cpp)
    target_include_directories(csv-test PRIVATE include)
    add_test(NAME csv COMMAND csv-test)
endif()

file(GLOB SQL_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/sql/*.sql")
set(SQL_HEADER "${CMAKE_CURRENT_BINARY_DIR}/sql_queries.hpp")
file(WRITE "${SQL_HEADER}" "#pragma once\nnamespace sql_queries {\n")
foreach(SQL_FILE IN LISTS SQL_FILES)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${SQL_FILE}")
    get_filename_component(SQL_NAME "${SQL_FILE}" NAME_WE)
    file(READ "${SQL_FILE}" SQL_TEXT)
    file(APPEND "${SQL_HEADER}" "inline constexpr const char* ${SQL_NAME} = R\"SQL(${SQL_TEXT})SQL\";\n")
endforeach()
file(APPEND "${SQL_HEADER}" "}\n")
target_include_directories(backend-service PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
