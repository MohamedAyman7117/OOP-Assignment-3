#include "BoardGame_Framework.h"
#include "NumericalXO_Game.h"
#include "MemoryXO_Game.h"
#include "PyramidXO_Game.h"
#include <iostream>
#include <limits>

void play_Numerical_xo() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_Memory_xo() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Pyramid_xo() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Numerical X-O (3x3)\n"
            << "2. Memory X-O (3x3)\n"
            << "3. Pyramid X-O\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) {
            break;
        }

        switch (choice) {
            case 1:
                play_Numerical_xo();
                break;

            case 2:
                play_Memory_xo();
                break;

            case 3:
                play_Pyramid_xo();
                break;

            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }

    return 0;
}