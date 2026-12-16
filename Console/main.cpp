#include "BoardGame_Framework.h"
#include <iostream>
#include <limits>
////////////////////////////////////// indvidual Games ///////////////////////////////
#include "SUS_XO.h"
#include "FourInARow.h"
#include "Tic_Tac_5x5.h"
#include "Word_Tic_Tac.h"
#include "MisereXO_Game.h"
#include "DiamondXO_Game.h"
#include "FourByFourXO_Game.h"
#include "PyramidXO_Game.h"
////////////////////////////////////// group Games /////////////////////////////////
#include "NumericalXO_Game.h"
#include "InfinityXO_Game.h"
#include "MemoryXO_Game.h"


void play_Game_1() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_2() {
    auto ui = std::make_shared<FourInARowUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_3() {
    auto ui = std::make_shared<tictoe5in5ConsleUI>();
    auto board = std::make_shared<Tic_Tac_5x5>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_4() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<Word_Tic_Tac>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_5() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_6() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_7() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_8() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_9() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_Game_10() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Game_11() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        std::cout << "\n=====================================\n"
            << "         FCAI Board Games Menu       \n"
            << "=====================================\n"
            << "1. SUS (3x3)\n"
            << "2. Four-in-a-row (6x7)\n"
            << "3. 5x5 Tic Tac Toe (5x5)\n"
            << "4. Word Tic-tac-toe (3x3)\n"
            << "5. Misere Tic Tac Toe (3x3)\n"
            << "6. Diamond Tic-Tac-Toe (5x5 Diamond)\n"
            << "7. 4x4 Tic-Tac-Toe (4x4)\n"
            << "8. Pyramid Tic-Tac-Toe (Pyramid)\n"
            << "9. Numerical Tic-Tac-Toe (3x3)\n"
            << "10. Infinity Tic-Tac-Toe (3x3)\n"
            << "11. Memory Tic-Tac-Toe (3x3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice) || std::cin.peek() != '\n') {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
        play_Game_1();
        break;
        case 2:
        play_Game_2();
        break;
        case 3:
        play_Game_3();
        break;
        case 4:
        play_Game_4();
        break;
        case 5:
        play_Game_5();
        break;
        case 6:
        play_Game_6();
        break;
        case 7:
        play_Game_7();
        break;
        case 8:
        play_Game_8();
        break;
        case 9:
        play_Game_9();
        break;
        case 10:
        play_Game_10();
        break;
        case 11:
        play_Game_11();
        break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}