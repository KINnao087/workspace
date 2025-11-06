cmake_minimum_required(VERSION 3.10)
project(ReactorProject8)

# usage: make distclean
add_custom_target(distclean
  COMMAND ${CMAKE_COMMAND} -E remove -f
          "${CMAKE_CURRENT_BINARY_DIR}/CMakeCache.txt"
          "${CMAKE_CURRENT_BINARY_DIR}/Makefile"
          "${CMAKE_CURRENT_BINARY_DIR}/cmake_install.cmake"
          "${CMAKE_CURRENT_BINARY_DIR}/install_manifest.txt"
          "${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json"
  COMMAND ${CMAKE_COMMAND} -E remove_directory "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles"
  COMMENT "Remove CMake-generated files (Makefile, Cache, CMakeFiles, ...)"
)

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
)
target_include_directories(oopsac PUBLIC ${OOPSAC_INCLUDE})


add_executable(tcpepoll tcpepoll.cpp)
target_link_libraries(tcpepoll PRIVATE oopsac)

add_executable(tcpclient tcpclient.cpp)
target_link_libraries(tcpclient PRIVATE oopsac)