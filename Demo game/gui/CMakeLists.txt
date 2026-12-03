cmake_minimum_required(VERSION 3.20)
project(XO_Windows LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(xo_windows WIN32
    XO-Windows.cpp
    XO_Game.cpp
    XO_Game.h
    BoardGame_Framework.h
)

if(WIN32)
    target_link_libraries(xo_windows PRIVATE gdi32 user32)
endif()