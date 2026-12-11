
cmake_minimum_required(VERSION 3.20)

project(kaheet VERSION 0.1.0 LANGUAGES C)

# C language configuration 

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# dependencies 

include(FetchContent)

# disable raylib examples and games
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

# fetch the exact raylib version specified 

FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git 
  GIT_TAG 5.5
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)

# POSIX threads including the MSYS2 winpthreads implementation 

find_package(Threads REQUIRED)

# Platform-specific source selection
if(WIN32)
  set(KAHEET_PLATFORM_SOURCES common/net_win32.c)
else()
  set(KAHEET_PLATFORM_SOURCES  
      common/net_posix.c
      common/plat.c
    )
endif()

# Shared common library 
add_library(
  kaheet-common
  STATIC
      ${KAHEET_PLATFORM_SOURCES}
)

target_include_directories(
  kaheet-common 
  PUBLIC
      "${CMAKE_CURRENT_SOURCE_DIR}/common"
)

target_link_libraries(
  kaheet-common 
  PUBLIC
      Threads::Threads 
)

# Windows socket library

if(WIN32)
  target_link_libraries(
    kaheet-common
    PUBLIC 
      ws2_32
  )
endif()

# Compiler warnings

function(kaheet_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(
      ${target}
      PRIVATE 
          -Wall
          -Wextra
    )
  endif()
endfunction()

kaheet_enable_warnings(kaheet-common)

# Server 

add_executable(
  kaheet-server
  server/main.c
  server/question_bank.c
)

target_link_libraries(
  kaheet-server
  PRIVATE
    kaheet-common 
)

kaheet_enable_warnings(kaheet-server)


# Client 

add_executable(
  kaheet-client
  client/main.c
  client/ui/theme.c
  client/ui/widgets.c
  client/ui/widget_demo.c
  client/ui/screen_title.c
  client/ui/screen_lobby.c
  client/ui/screen_host_lobby.c
  client/ui/screen_question.c
  client/ui/screen_host_question.c
  client/ui/screen_result.c
  client/ui/screen_leaderboard.c
  client/ui/screen_podium.c
  client/ui/screen_error.c
)

target_include_directories(
  kaheet-client
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/client"
)

target_link_libraries(
  kaheet-client
  PRIVATE
    kaheet-common
    raylib 
)

kaheet_enable_warnings(kaheet-client)

add_custom_command(
  TARGET kaheet-client POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:kaheet-client>/assets"
)

# Bot 

add_executable(
  kaheet-bot
  bot/main.c 
)

target_link_libraries(
  kaheet-bot
  PRIVATE
    kaheet-common 
)

kaheet_enable_warnings(kaheet-bot)


# Tests 

enable_testing()

add_executable(
  kaheet-tests
  tests/test_main.c
  tests/test_event_queue.c
  client/event_queue.c
  tests/test_csv.c
  server/question_bank.c
)

target_include_directories(
  kaheet-tests
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/client"
    "${CMAKE_CURRENT_SOURCE_DIR}/server"
)

# Lets tests load the real banks in data/questions/
target_compile_definitions(
  kaheet-tests
  PRIVATE
    KAHEET_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/questions"
)

target_link_libraries(
  kaheet-tests
  PRIVATE
    kaheet-common
)

kaheet_enable_warnings(kaheet-tests)

add_test(
  NAME kaheet-tests 
  COMMAND kaheet-tests
)

set_tests_properties(kaheet-tests PROPERTIES TIMEOUT 60)


# TCP networking tests
add_executable(
  kaheet-net-tests
  tests/test_net.c
)

target_link_libraries(
  kaheet-net-tests
  PRIVATE
    kaheet-common
    Threads::Threads
)

kaheet_enable_warnings(kaheet-net-tests)

add_test(
  NAME kaheet-net-tests
  COMMAND kaheet-net-tests
)

set_tests_properties(kaheet-net-tests PROPERTIES TIMEOUT 60)
