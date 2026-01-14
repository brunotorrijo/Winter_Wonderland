cmake_minimum_required(VERSION 3.5...3.27)

project(glad)

add_library(glad include/glad/gl.h src/gl.c)
target_include_directories(glad PUBLIC include/)