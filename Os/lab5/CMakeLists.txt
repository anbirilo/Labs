cmake_minimum_required(VERSION 3.14)
project(lab5_named_pipes CXX)

set(CMAKE_CXX_STANDARD 17)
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

option(LAB5_BUILD_TESTS "Build additional Lab 5 tests" OFF)
if(LAB5_BUILD_TESTS)
  add_executable(rwlock_test tests/rwlock_test.cpp)
  add_executable(client_launcher tests/client_launcher.cpp)
  set_target_properties(rwlock_test client_launcher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  )
  if(MINGW)
    target_link_options(rwlock_test PRIVATE -static)
    target_link_options(client_launcher PRIVATE -static)
  endif()
endif()
