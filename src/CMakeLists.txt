# 包含当前目录头文件
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# 包含 MySQL 头文件
include_directories(${MYSQL_INCLUDE_DIRS})

# 添加所有源文件
file(GLOB SOURCES *.cpp *.c)
add_executable(${PROJECT_NAME} ${SOURCES})

# 链接 MySQL 库
target_link_libraries(${PROJECT_NAME} PRIVATE ${MYSQL_LINK_LIBRARIES})

# 设置输出目录 (可选)
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin
)