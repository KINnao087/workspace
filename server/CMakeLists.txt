cmake_minimum_required(VERSION 3.10)
project(SocketProject)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# 设置构建类型为 Debug
set(CMAKE_BUILD_TYPE Debug)
# 添加调试选项，通常 CMake 会自动添加 -g，但如果需要手动配置，可以这样做
set(CMAKE_CXX_FLAGS_DEBUG "-g")

set(OOPSAC_DIR ${PROJECT_SOURCE_DIR}/../TCP)
add_library(oopsac
    ${OOPSAC_DIR}/OOPSAC/OOPClient.cpp
    ${OOPSAC_DIR}/OOPSAC/OOPServer.cpp
    ${OOPSAC_DIR}/OOPSAC/Socket.cpp
)

# include_directories(${CMAKE_CURRENT_SOURCE_DIR}/socket)
target_include_directories(oopsac PUBLIC ${OOPSAC_DIR})

add_executable(tcpclient tcpclient.cpp)
target_link_libraries(tcpclient PRIVATE oopsac)
add_executable(tcpepoll tcpepoll.cpp)
target_link_libraries(tcpepoll PRIVATE oopsac)