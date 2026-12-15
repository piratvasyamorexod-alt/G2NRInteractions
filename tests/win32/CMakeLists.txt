cmake_minimum_required(VERSION 3.20)
project(DialogueMouseTest LANGUAGES CXX)
enable_testing()

add_executable(mouse_direct_input mouse_direct_input.cpp)
target_compile_features(mouse_direct_input PRIVATE cxx_std_17)
add_test(NAME mouse-direct-input COMMAND mouse_direct_input)
