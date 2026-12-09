cmake_minimum_required(VERSION 4.4)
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

        src/pages/option.cpp
        src/pages/insert.cpp
)

#  有一个警告都会使构建失败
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
