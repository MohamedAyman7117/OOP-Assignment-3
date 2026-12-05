#include "NumericalXO_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>

////////////////////////////////////// MOHAMED PART //////////////////////////////////////////

// make default constructor with empty 3x3 board

NumericalBoard :: NumericalBoard() : bgf::Board<int>(3,3,EMPTY){};

// checking inputs bounds & even/odd status

bool NumericalBoard::matches_parity(int num, NumberParity parity) {

    // check bounds
    if (num<1 || num>9) return false;
    // check odd
    if (parity == NumberParity::ODD) return (num%2==1);
    // check even
    if (parity == NumberParity::EVEN) return (num%2==0);

    return false;
}

// update board while playing (move)

bool NumericalBoard::update_board(const bgf::Move<int> &move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // check if move is not outbound
    if (!in_bounds(x,y)) return false;

    // check if cell is empty (can make a move)
    if (board[x][y] != EMPTY) return false;

    // check if number used is valid
    if (!is_number_available(num)) return false;

    // check if next play expected is valid
    NumberParity expected_play;
    int parity;

    if (n_moves % 2 == 0 ) {
        expected_play = NumberParity::ODD;
        parity = 1;
    }
    else {
        expected_play = NumberParity::EVEN;
        parity = 2;
    }

    if (!matches_parity(num, expected_play)) return false;

    // if all is true then make the move

    board[x][y] = num;
    ++n_moves;
    used_numbers.insert(num);
    move_history.push_back(move);
    move_owners.push_back(parity);

    return true;
}

// Undo move for backtracking step

bool NumericalBoard::undo_move(const bgf::Move<int> &move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // check if there isn't last move or it is outbound
    if (move_history.empty() || !in_bounds(x,y)) return false;

    // make variable takes the last move
    const bgf::Move<int> &last_move = move_history.back();

    // make sure that its the last move

    if (last_move.get_symbol() != num || last_move.get_x() != x || last_move.get_y() != y) return false;

    // if all conditions is true , undo move

    board[x][y] = EMPTY;
    --n_moves;
    used_numbers.erase(num);
    move_history.pop_back();
    if (!move_owners.empty()) {
        move_owners.pop_back();
    }
    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////// AHMED SAMEH PART //////////////////////////////////////////

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3)
{

}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const
{
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n    ";

    for (int j = 0; j < cols; ++j)
    {
        std::cout << std::setw(cell_width + 1) << j;
    }
        std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

        for (int i = 0; i < rows; ++i)
        {
            std::cout << std::setw(2) << i << " |";

            for (int j = 0; j < cols; ++j)
            {
                if (matrix[i][j] == 0)
                    std::cout << std::setw(cell_width) << '.' << " |";
                else
                    std::cout << std::setw(cell_width) << matrix[i][j] << " |";
            }

            std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
        }

        std::cout << std::endl;

}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, int symbol, NumberParity parity) -> std::shared_ptr<bgf::Player<int>>
    { 
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);

        case bgf::PlayerType::AI:
            return std::make_shared<NumericalMinimaxPlayer>(name, symbol, parity);

        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return
    {
        create_player("Player 1 (Odd)", 1, NumberParity::ODD),
        create_player("Player 2 (Even)", 2, NumberParity::EVEN)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player)
{
    NumberParity parity = (player.get_symbol() == 1) ? NumberParity::ODD : NumberParity::EVEN;

    std::cout << "\n" << player.get_name();
    const auto* num_board = dynamic_cast<const NumericalBoard*>(player.get_board_ptr());
    if (num_board != nullptr) {
        std::vector<int> available = num_board->get_available_numbers(parity);
        std::cout << " | Available numbers: ";
        for (int n : available) {
            std::cout << n << " ";
        }
    }

    int x, y, num;
    std::cout << "\nEnter row (0-2), column (0-2), and number: ";
    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2), and number: ";
    }

    return bgf::Move<int>(x, y, num);
}


//////////////////////////////////////////////////////////////////////////////////////////////