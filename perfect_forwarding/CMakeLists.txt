cmake_minimum_required(VERSION 3.21)
project(perfect_forwarding)

# 万能引用与 std::forward 自 C++11 起提供
set(CMAKE_CXX_STANDARD 11)

# 可以使用中文正常显示
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/source-charset:utf-8>")

# 添加可执行文件
add_executable(${PROJECT_NAME} main.cpp)