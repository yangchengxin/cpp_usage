cmake_minimum_required(VERSION 3.21)
project(mutexusage)

# shared_mutex / shared_lock 需要 C++17
set(CMAKE_CXX_STANDARD 17)

# 添加可执行文件
add_executable(${PROJECT_NAME} mutexusage.cc)
