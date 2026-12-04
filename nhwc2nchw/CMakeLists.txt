cmake_minimum_required(VERSION 3.21)
project(nhwc2nchw)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 变换实现（静态库）
add_library(${PROJECT_NAME}_lib STATIC src/nhwc2nchw.cc)
target_include_directories(${PROJECT_NAME}_lib PUBLIC include)

# 示例程序
add_executable(${PROJECT_NAME}_demo main.cc)
target_link_libraries(${PROJECT_NAME}_demo PRIVATE ${PROJECT_NAME}_lib)