cmake_minimum_required(VERSION 3.10)
project(ReactorProject8)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_FLAGS_DEBUG "-g")

set(OOPSAC_SRC ${PROJECT_BINARY_DIR}/../TCP/OOPSAC/src)
set(OOPSAC_INCLUDE ${PROJECT_BINARY_DIR}/../TCP/OOPSAC/header)
add_library(oopsac
    ${OOPSAC_SRC}/OOPClient.cpp
    ${OOPSAC_SRC}/OOPServer.cpp
    ${OOPSAC_SRC}/Socket.cpp
    ${OOPSAC_SRC}/InetAddr.cpp
    ${OOPSAC_SRC}/Epoll.cpp
    ${OOPSAC_SRC}/Channel.cpp
    ${OOPSAC_SRC}/tools.cpp
    ${OOPSAC_SRC}/EventLoop.cpp
    ${OOPSAC_SRC}/Accepter.cpp
    ${OOPSAC_SRC}/Connection.cpp
    ${OOPSAC_SRC}/Buffer.cpp
    ${OOPSAC_SRC}/EchoServer.cpp
    ${OOPSAC_SRC}/ThreadPool.cpp
    ${OOPSAC_SRC}/Timestamp.cpp
)
target_include_directories(oopsac PUBLIC ${OOPSAC_INCLUDE})
find_package(Threads REQUIRED)
target_link_libraries(oopsac PRIVATE Threads::Threads)


add_executable(tcpepoll tcpepoll.cpp)
target_link_libraries(tcpepoll PRIVATE oopsac)
target_link_libraries(tcpepoll PRIVATE Threads::Threads)

add_executable(tcpclient tcpclient.cpp)
target_link_libraries(tcpclient PRIVATE oopsac)
target_link_libraries(tcpclient PRIVATE Threads::Threads)