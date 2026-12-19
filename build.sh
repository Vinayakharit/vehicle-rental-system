#!/bin/sh
# Linux / macOS build
g++ -std=c++17 -O2 -Iinclude -Ithird_party src/*.cpp main.cpp -o rental -lpthread && echo "Build complete: ./rental"
