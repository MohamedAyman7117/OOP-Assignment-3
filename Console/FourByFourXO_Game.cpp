
#include "FourByFourXO_Game.h"
#include <cstdlib>
#include <limits>
#include <algorithm>
#include <random>
using namespace std;


// 1. Constructor

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK)
{
    board[0][0] = 'O';
    board[0][1] = 'X';
    board[0][2] = 'O';
    board[0][3] = 'X';

    board[3][0] = 'X';
    board[3][1] = 'O';
    board[3][2] = 'X';
    board[3][3] = 'O';
}


// 2. Update Board

bool FourByFourBoard::update_board(
    const bgf::Move<char>& move)
{
    if (!move.has_origin())
        return false;

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();

    int x = move.get_x();
    int y = move.get_y();

    char symbol = move.get_symbol();

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (!in_bounds(from_x, from_y))
        return false;

    if (!in_bounds(x, y))
        return false;

    if (board[from_x][from_y] != symbol)
        return false;

    if (board[x][y] != BLANK)
        return false;

    if (abs(from_x - x) + abs(from_y - y) != 1)
        return false;

    board[x][y] = symbol;
    board[from_x][from_y] = BLANK;

    n_moves++;

    return true;
}


// 3. Undo Move

bool FourByFourBoard::undo_move(
    const bgf::Move<char>& move)
{
    if (!move.has_origin())
        return false;

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();

    int x = move.get_x();
    int y = move.get_y();

    char symbol = move.get_symbol();

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (!in_bounds(from_x, from_y))
        return false;

    if (!in_bounds(x, y))
        return false;

    if (n_moves == 0)
        return false;

    if (board[x][y] != symbol)
        return false;

    if (board[from_x][from_y] != BLANK)
        return false;

    if (abs(from_x - x) + abs(from_y - y) != 1)
        return false;

    board[from_x][from_y] = symbol;
    board[x][y] = BLANK;

    n_moves--;

    return true;
}


// 4. Check Winner

bool FourByFourBoard::is_win(
    const bgf::Player<char>& player) const
{
    char symbol = player.get_symbol();

    if (symbol != 'X' && symbol != 'O')
        return false;

    // Horizontal

    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            if (board[i][j] == symbol &&
                board[i][j + 1] == symbol &&
                board[i][j + 2] == symbol)
            {
                return true;
            }
        }
    }

    // Vertical

    for (int i = 0; i < 2; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (board[i][j] == symbol &&
                board[i + 1][j] == symbol &&
                board[i + 2][j] == symbol)
            {
                return true;
            }
        }
    }

    // Main Diagonal

    for (int i = 0; i < 2; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            if (board[i][j] == symbol &&
                board[i + 1][j + 1] == symbol &&
                board[i + 2][j + 2] == symbol)
            {
                return true;
            }
        }
    }

    // Reverse Diagonal

    for (int i = 0; i < 2; i++)
    {
        for (int j = 2; j < 4; j++)
        {
            if (board[i][j] == symbol &&
                board[i + 1][j - 1] == symbol &&
                board[i + 2][j - 2] == symbol)
            {
                return true;
            }
        }
    }

    return false;
}


// 5. Check Draw

bool FourByFourBoard::is_draw(
    const bgf::Player<char>& player) const
{
    if (is_win(player))
        return false;

    char opponent;

    if (player.get_symbol() == 'X')
        opponent = 'O';
    else
        opponent = 'X';

    return get_valid_moves(opponent).empty();
}


// 6. Clone Board

unique_ptr<bgf::Board<char>>
FourByFourBoard::clone() const
{
    return make_unique<FourByFourBoard>(*this);
}


// 7. Get Valid Moves

vector<bgf::Move<char>>
FourByFourBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O')
        return moves;

    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (board[i][j] == symbol)
            {
                // Up

                if (in_bounds(i - 1, j) &&
                    board[i - 1][j] == BLANK)
                {
                    moves.push_back(
                        bgf::Move<char>(
                            i - 1, j, symbol, i, j));
                }

                // Down

                if (in_bounds(i + 1, j) &&
                    board[i + 1][j] == BLANK)
                {
                    moves.push_back(
                        bgf::Move<char>(
                            i + 1, j, symbol, i, j));
                }

                // Left

                if (in_bounds(i, j - 1) &&
                    board[i][j - 1] == BLANK)
                {
                    moves.push_back(
                        bgf::Move<char>(
                            i, j - 1, symbol, i, j));
                }

                // Right

                if (in_bounds(i, j + 1) &&
                    board[i][j + 1] == BLANK)
                {
                    moves.push_back(
                        bgf::Move<char>(
                            i, j + 1, symbol, i, j));
                }
            }
        }
    }

    return moves;
}


// 8. Console UI Constructor

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}


// 9. Setup Players

array<shared_ptr<bgf::Player<char>>, 2>
FourByFourConsoleUI::setup_players()
{
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++)
    {
        char symbol;
        string label;

        if (i == 0)
        {
            symbol = 'X';
            label = "Player X";
        }
        else
        {
            symbol = 'O';
            label = "Player O";
        }

        string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
        {
            players[i] =
                make_shared<bgf::RandomPlayer<char>>(
                    name, symbol);
        }
        else if (type == bgf::PlayerType::AI)
        {
            players[i] =
                make_shared<FourByFourAI>(name, symbol);
        }
        else
        {
            players[i] =
                make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN);
        }
    }

    return players;
}


// 10. Get Human Move

optional<bgf::Move<char>>
FourByFourConsoleUI::get_human_move(
    const bgf::Player<char>& player)
{
    int from_x, from_y;
    int x, y;

    cout << player.get_name()
         << " (" << player.get_symbol() << ")\n";

    cout << "Enter old row and column: ";
    cout << "then new row and column: ";

    while (!(cin >> from_x >> from_y >> x >> y) ||
           from_x < 0 || from_x > 3 ||
           from_y < 0 || from_y > 3 ||
           x < 0 || x > 3 ||
           y < 0 || y > 3)
    {
        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(), '\n');

        cout << "Invalid input. Try again: ";
    }

    return bgf::Move<char>(
        x, y, player.get_symbol(), from_x, from_y);
}


FourByFourAI::FourByFourAI(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}


int FourByFourAI::minimax(
    bgf::Board<char>& sim_board,
    int depth, bool maximizing)
{
    char opponent;

    if (symbol == 'X')
        opponent = 'O';
    else
        opponent = 'X';

    bgf::Player<char> enemy(
        "Enemy", opponent, bgf::PlayerType::HUMAN);

    if (sim_board.is_win(*this))
        return 100 + depth;

    if (sim_board.is_win(enemy))
        return -100 - depth;

    if (depth == 0){
        int score = 0;

        for (int i = 1; i < 3; i++) {
            for (int j = 1; j < 3; j++) {
                if (sim_board.get_cell(i, j) == symbol) {
                    score += 3;
                }
                else if (sim_board.get_cell(i, j) == opponent) {
                    score -= 3;
                }
            }
        }

        return score;
        
    }

    char current_symbol;

    if (maximizing)
        current_symbol = symbol;
    else
        current_symbol = opponent;

    vector<bgf::Move<char>> moves =
        sim_board.get_valid_moves(current_symbol);

    if (moves.empty())
        return 0;

    int best;

    if (maximizing)
        best = -1000;
    else
        best = 1000;

    for (bgf::Move<char> move : moves)
    {
        if (!sim_board.update_board(move))
            continue;

        int score = minimax(
            sim_board, depth - 1, !maximizing);

        sim_board.undo_move(move);

        if (maximizing)
            best = max(best, score);
        else
            best = min(best, score);
    }

    return best;
}


optional<bgf::Move<char>> FourByFourAI::choose_move()
{
    if (get_board_ptr() == nullptr)
        return nullopt;

    unique_ptr<bgf::Board<char>> copy =
        get_board_ptr()->clone();

    vector<bgf::Move<char>> moves =
        copy->get_valid_moves(symbol);

    static mt19937 rng(random_device{}());

    shuffle(moves.begin(), moves.end(), rng);

    int best_score = -1000;

    optional<bgf::Move<char>> best_move;

    for (bgf::Move<char> move : moves)
    {
        if (!copy->update_board(move))
            continue;

        int score = minimax(*copy, 3, false);

        copy->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}