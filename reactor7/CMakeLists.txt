cmake_minimum_required(VERSION 3.10)
project(ReactorProject7)

# usage: make distclean
add_custom_target(distclean
  COMMAND ${CMAKE_COMMAND} -E remove -f
          "${CMAKE_BINARY_DIR}/CMakeCache.txt"
          "${CMAKE_BINARY_DIR}/Makefile"
          "${CMAKE_BINARY_DIR}/cmake_install.cmake"
          "${CMAKE_BINARY_DIR}/install_manifest.txt"
          "${CMAKE_BINARY_DIR}/compile_commands.json"
  COMMAND ${CMAKE_COMMAND} -E remove_directory "${CMAKE_BINARY_DIR}/CMakeFiles"
  COMMENT "Remove CMake-generated files (Makefile, Cache, CMakeFiles, ...)"
)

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
    ${OOPSAC_DIR}/EventLoop.cpp
)
target_include_directories(oopsac PUBLIC ${OOPSAC_DIR})


add_executable(tcpepoll tcpepoll.cpp)
target_link_libraries(tcpepoll PRIVATE oopsac)

add_executable(tcpclient tcpclient.cpp)
target_link_libraries(tcpclient PRIVATE oopsac)