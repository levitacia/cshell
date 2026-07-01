cmake_minimum_required(VERSION 3.19 FATAL_ERROR)

project(shell LANGUAGES C)

set(SOURCES
  main.c
  utils/utils.c
  utils/history.c
)

add_executable(shell ${SOURCES})
