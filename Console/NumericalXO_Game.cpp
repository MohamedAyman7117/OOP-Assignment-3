#include "NumericalXO_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <algorithm>
using namespace std;
////////////////////////////////////// MOHAMED PART //////////////////////////////////////////

// make default constructor with empty 3x3 board

NumericalBoard :: NumericalBoard() : bgf::Board<int>(3,3,EMPTY){};

// checking if number is available

bool NumericalBoard::is_number_available(int num) const{
    if (num < 1 || num > 9) {
        return false;
    }
    return used_numbers.find(num) == used_numbers.end();
}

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

/////////////////////////////////////////////Nour Part////////////////////////////////////////
bool NumericalBoard::line_sums_to_target(int a, int b, int c) const {
    if (a+b+c==15 and a!=0 and b!=0 and c!=0) return true;
    else return false;
}
bool NumericalBoard::is_win(const bgf::Player<int> &player) const {

        for (int i = 0; i < 3; ++i) {
            // row check
            if (line_sums_to_target(board[i][0], board[i][1], board[i][2])) return true;
            // column check
            if (line_sums_to_target(board[0][i], board[1][i], board[2][i])) return true;
        }
        // diagonal check
        if (line_sums_to_target(board[0][0], board[1][1], board[2][2])) return true;
        if (line_sums_to_target(board[0][2], board[1][1], board[2][0])) return true;

        return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int> &player) const {

    return is_board_full() and !is_win(player);
}
bool NumericalBoard::is_board_full() const {
    return n_moves == 9;
}
std::vector<int> NumericalBoard::get_available_numbers(NumberParity parity) const {
    std::vector<int>v;
    for (int i = 1; i <= 9; ++i) {
        if (matches_parity(i,parity) and is_number_available(i)) {
            v.push_back(i);
        }
    }
    return  v;
}
std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    NumberParity parity = (n_moves % 2 == 0)?NumberParity::ODD :NumberParity::EVEN;
    return get_valid_moves_for_parity(parity);
}

std::vector<bgf::Move<int>>NumericalBoard:: get_valid_moves_for_parity(NumberParity parity ) const {
std::vector<bgf::Move<int>> mv;std::vector<int> nums = get_available_numbers(parity);
    for (int i = 0; i <= 2; ++i) {
        for (int j = 0; j <= 2; ++j) {
            if (board[i][j] == EMPTY) {
                for (int n : nums) {
                    mv.push_back(bgf::Move<int>(i, j, n));
                }
            }
        }
    }
    return mv;
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone()const {
return  std::make_unique<NumericalBoard>(*this);
}


std::optional<bgf::Move<int>>NumericalBoard::get_last_move() const {

if (move_history.empty()) {
    return std::nullopt;
}
    else {
      return   move_history.back();
    }

}

const std::vector<bgf::Move<int> > &NumericalBoard::get_move_history() const {
    return move_history;
}
//////////////////////////////////////////////////////////////////////////////////////////////////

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

        int choice = 0;
        std::cout << "Select " << label << " type:\n"
                  << "1. Human\n"
                  << "2. Random\n"
                  << "Choose (1-2): ";

        while (!(std::cin >> choice) || std::cin.peek() != '\n' || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice, please Enter only 1 or 2 : ";
        }

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        }

        return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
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
