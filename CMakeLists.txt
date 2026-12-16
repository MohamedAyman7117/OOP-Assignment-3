cmake_minimum_required(VERSION 4.3)
project(OOP_Assignment_3)

set(CMAKE_CXX_STANDARD 17)

include_directories(.)

add_executable(OOP_Assignment_3
        BoardGame_Framework.h
        DiamondXO_Game.cpp
        DiamondXO_Game.h
        FourByFourXO_Game.cpp
        FourByFourXO_Game.h
        FourInARow.cpp
        FourInARow.h
        InfinityXO_Game.cpp
        InfinityXO_Game.h
        main.cpp
        MemoryXO_Game.cpp
        MemoryXO_Game.h
        MisereXO_Game.cpp
        MisereXO_Game.h
        NumericalXO_Game.cpp
        NumericalXO_Game.h
        PyramidXO_Game.cpp
        PyramidXO_Game.h
        SUS_XO.cpp
        SUS_XO.h
        Tic_Tac_5x5.cpp
        Tic_Tac_5x5.h
        Word_Tic_Tac.cpp
        Word_Tic_Tac.h)
