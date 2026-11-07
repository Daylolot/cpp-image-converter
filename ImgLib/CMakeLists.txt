cmake_minimum_required(VERSION 3.11)
project(ImgLib CXX)
set(CMAKE_CXX_STANDARD 17)

find_package(JPEG REQUIRED)

add_library(ImgLib STATIC
    img_lib.h img_lib.cpp
    ppm_image.h ppm_image.cpp
    jpeg_image.h jpeg_image.cpp
    bmp_image.h bmp_image.cpp pack_defines.h)

target_link_libraries(ImgLib PUBLIC JPEG::JPEG)
