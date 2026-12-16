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
        Tic_Tac_5x5.h
        Tic_Tac_5x5.cpp
        Word_Tic_Tac.h
        Word_Tic_Tac.cpp)
