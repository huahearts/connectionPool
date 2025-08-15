cmake_minimum_required(VERSION 3.10)
project(ConnectionPool)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 20)

# 查找 MySQL
find_package(PkgConfig REQUIRED)
pkg_check_modules(MYSQL REQUIRED mysqlclient)

# 添加源代码子目录
add_subdirectory(src)

target_compile_options(ConnectionPool PUBLIC -g)