cmake_minimum_required(VERSION 3.20)
project(contact_manager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(
    ${PROJECT_NAME}
        main.cpp

        src/contact-manager.cpp
        src/displayer.cpp
        src/common/contact.cpp
        src/terminal.cpp

        src/pages/insert.cpp
        src/pages/list.cpp
        src/pages/detail.cpp
)

if(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG_MODE)
endif()

#  One error makes this whole thing fail
target_compile_options(
    ${PROJECT_NAME} PRIVATE
        -Wall -Wextra -Werror
)

target_include_directories(
    ${PROJECT_NAME} PRIVATE
        src/
)

target_link_libraries(
    ${PROJECT_NAME} PRIVATE
        stdc++exp
)
