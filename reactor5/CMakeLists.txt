cmake_minimum_required(VERSION 3.10)
project(ReactorProject5)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_FLAGS_DEBUG "-g")


set(OOPSAC_DIR ${PROJECT_BINARY_DIR}/../TCP/OOPSAC)
add_library(oopsac
    ${OOPSAC_DIR}/OOPClient.cpp
    ${OOPSAC_DIR}/OOPServer.cpp
    ${OOPSAC_DIR}/Socket.cpp
    ${OOPSAC_DIR}/InetAddr.cpp
    ${OOPSAC_DIR}/Epoll.cpp
    ${OOPSAC_DIR}/Channel.cpp
    ${OOPSAC_DIR}/tools.cpp
)
target_include_directories(oopsac PUBLIC ${OOPSAC_DIR})


add_executable(tcpepoll tcpepoll.cpp)
target_link_libraries(tcpepoll PRIVATE oopsac)

add_executable(tcpclient tcpclient.cpp)
target_link_libraries(tcpclient PRIVATE oopsac)