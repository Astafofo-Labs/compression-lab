cmake_minimum_required(VERSION 3.16)
project(compression_lab LANGUAGES CXX)

add_executable(compression-lab src/main.cpp)
target_compile_features(compression-lab PRIVATE cxx_std_17)
