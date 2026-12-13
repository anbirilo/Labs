cmake_minimum_required(VERSION 3.14)
project(lab5_named_pipes CXX)

# C++20 is required for std::binary_semaphore (lecture 9).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/utf-8 /W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_executable(Server server.cpp)
add_executable(Client client.cpp)

if(WIN32)
  target_link_libraries(Server PRIVATE ws2_32)
  target_link_libraries(Client PRIVATE ws2_32)
endif()

if(MINGW)
  # Make the executables independent of MinGW runtime DLLs.
  target_link_options(Server PRIVATE -static)
  target_link_options(Client PRIVATE -static)
endif()

# Convenient output: Server.exe and Client.exe in one directory, because the
# server starts Client.exe from its own directory.
set_target_properties(Server Client PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

