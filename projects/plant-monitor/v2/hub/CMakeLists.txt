# ESP-IDF project for the V2 hub, ESP32-S3 (A-211). Build: idf.py set-target esp32s3 && idf.py build
# The pure-C hub logic lives in ../src and ../include and is compiled unchanged (main/CMakeLists.txt).
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(nw_hub)
