#include "MisereXO_Game.h"
#include <iostream>
#include <limits>
#include <utility>
#include <algorithm>

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3)
{
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            board[i][j] = BLANK;
        }
    }
    n_moves = 0;
}

bool MisereBoard::has_three_in_line(char symbol) const
{
    for (int i = 0; i < 3; ++i)
    {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol)
            return true;

        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)
            return true;
    }

    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol)
        return true;

    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol)
        return true;

    return false;
}

bool MisereBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return false;

    if (board[x][y] != BLANK || (sym != 'X' && sym != 'O'))
        return false;

    board[x][y] = sym;
    ++n_moves;

    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (x < 0 || x >= 3 || y < 0 || y >= 3 || board[x][y] == BLANK)
        return false;

    board[x][y] = BLANK;
    --n_moves;

    return true;
}

bool MisereBoard::is_win(const bgf::Player<char>& player) const
{
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const
{
    return has_three_in_line(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && !has_three_in_line('X') && !has_three_in_line('O');
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const
{
	std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const
{
	return std::make_unique<MisereBoard>(*this);
}

//----------------------------------------------------------------------------------------//

MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char MisereMinimaxPlayer::opponent_symbol() const
{
    return (get_symbol() == 'X') ? 'O' : 'X';
}

int MisereMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const
{
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    
    if (sim_board.is_lose(*this))
        return depth - 10;

    if (sim_board.is_lose(opponent))
        return 10 - depth;

    if (sim_board.is_draw(*this))
        return 0;

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(get_symbol()))
        {
            sim_board.update_board(move);

            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));

            sim_board.undo_move(move);
        }
        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();

        for (const auto& move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);

            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));

            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move()
{
    const auto* board = get_board_ptr();
    if (!board)
        return std::nullopt;

    auto sim_board = board->clone();
    if (!sim_board)
        return std::nullopt;

    auto valid_moves = sim_board->get_valid_moves(get_symbol());
    if (valid_moves.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : valid_moves)
    {
        sim_board->update_board(move);

        int score = minimax(*sim_board, 0, false);

        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

//----------------------------------------------------------------------------------------//
MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3)
{

}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

        
            switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<MisereMinimaxPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
    };

    return
    {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 2): ";

        if (!(std::cin >> x >> y))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter two numbers.\n";
            continue;
        }

        if (x < 0 || x >= 3 || y < 0 || y >= 3)
        {
            std::cout << "Coordinates out of bounds (0 to 2). Try again.\n";
            continue;
        }

        break;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}