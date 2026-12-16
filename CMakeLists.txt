cmake_minimum_required(VERSION 4.3)
project(OOP_Assignment_3)

set(CMAKE_CXX_STANDARD 17)

include_directories(.)

add_executable(OOP_Assignment_3
        BoardGame_Framework.h
        main.cpp
        MemoryXO_Game.cpp
        MemoryXO_Game.h
        NumericalXO_Game.cpp
        NumericalXO_Game.h
        FourByFourXO_Game.cpp
        FourByFourXO_Game.h
        InfinityXO_Game.cpp)
