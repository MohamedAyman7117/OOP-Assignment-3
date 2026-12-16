#include "DiamondXO_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <utility>

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5)
{
    for (int i = 0; i < 5; ++i)
    {
        for (int j = 0; j < 5; ++j)
        {
            board[i][j] = is_inside_diamond(i, j) ? BLANK : BLOCKED;
        }
    }
    n_moves = 0;
}

bool DiamondBoard::is_inside_diamond(int r, int c) const
{
    if (r < 0 || r >= 5 || c < 0 || c >= 5)
        return false;

    return std::abs(r - 2) + std::abs(c - 2) <= 2;
}

bool DiamondBoard::check_diamond_win(char symbol) const
{
    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    bool has3[4] = { false, false, false, false };
    bool has4[4] = { false, false, false, false };

    for (int r = 0; r < 5; ++r)
    {
        for (int c = 0; c < 5; ++c)
        {
            if (!is_inside_diamond(r, c) || board[r][c] != symbol)
                continue;

            for (int d = 0; d < 4; ++d)
            {
                int count = 1;
                while (is_inside_diamond(r + count * dr[d], c + count * dc[d]) && board[r + count * dr[d]][c + count * dc[d]] == symbol)
                {
                    ++count;
                }

                if (count >= 3)
                    has3[d] = true;

                if (count >= 4)
                    has4[d] = true;
            }
        }
    }

    for (int d3 = 0; d3 < 4; ++d3)
    {
        for (int d4 = 0; d4 < 4; ++d4)
        {
            if (has3[d3] && has4[d4] && d3 != d4)
                return true;
        }
    }

    return false;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_inside_diamond(x, y))
        return false;
    if (board[x][y] != BLANK || (sym != 'X' && sym != 'O'))
        return false;

    board[x][y] = sym;
    ++n_moves;

    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!is_inside_diamond(x, y) || board[x][y] == BLANK)
        return false;

    board[x][y] = BLANK;
    --n_moves;

    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const
{
    return check_diamond_win(player.get_symbol());
}

bool DiamondBoard::is_lose(const bgf::Player<char>& player) const
{
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';

    return check_diamond_win(opp);
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 13 && !check_diamond_win('X') && !check_diamond_win('O');
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 5; ++i)
    {
        for (int j = 0; j < 5; ++j)
        {
            if (is_inside_diamond(i, j) && board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const
{
    return std::make_unique<DiamondBoard>(*this);
}

//-------------------------------------------------------------------------------------//

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{

}

char DiamondAIPlayer::opponent_symbol() const
{
    return (get_symbol() == 'X') ? 'O' : 'X';
}

int DiamondAIPlayer::evaluate_board(const bgf::Board<char>& sim_board) const
{
    const auto* d_board = dynamic_cast<const DiamondBoard*>(&sim_board);

    if (!d_board)
        return 0;

    char my_sym = get_symbol();
    char opp_sym = opponent_symbol();
    int score = 0;

    if (d_board->board[2][2] == my_sym)
        score += 15;
    else if (d_board->board[2][2] == opp_sym)
        score -= 15;

    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < 5; ++r)
    {
        for (int c = 0; c < 5; ++c)
        {
            char cell = d_board->board[r][c];

            if (cell != my_sym && cell != opp_sym)
                continue;

            int sign = (cell == my_sym) ? 1 : -1;

            for (int d = 0; d < 4; ++d)
            {
                int count = 1;

                while (d_board->is_inside_diamond(r + count * dr[d], c + count * dc[d]) &&
                    d_board->board[r + count * dr[d]][c + count * dc[d]] == cell)
                {
                    ++count;
                }

                if (count == 2)
                    score += sign * 10;
                else if (count == 3)
                    score += sign * 40;
                else if (count >= 4)
                    score += sign * 100;
            }
        }
    }

    return score;
}

int DiamondAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int my_best, int opp_best, bool is_maximizing) const
{
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(*this))
        return 10000 + depth;

    if (sim_board.is_win(opponent))
        return -10000 - depth;

    if (sim_board.is_draw(*this) || depth == 0)
        return evaluate_board(sim_board);

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(get_symbol()))
        {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth - 1, my_best, opp_best, false));
            sim_board.undo_move(move);

            my_best = std::max(my_best, best_score);
            if (opp_best <= my_best)
                break; 
        }
        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();

        for (const auto& move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth - 1, my_best, opp_best, true));
            sim_board.undo_move(move);

            opp_best = std::min(opp_best, best_score);
            if (opp_best <= my_best)
                break; 
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move()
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
        int score = minimax(
            *sim_board, MAX_DEPTH - 1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            false
        );
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

//-------------------------------------------------------------------------------------//

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(5)
{

}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, char symbol)->std::shared_ptr<bgf::Player<char>>
    {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            switch (type)
            {
                case bgf::PlayerType::RANDOM:
                    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
                case bgf::PlayerType::AI:
                    return std::make_shared<DiamondAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;

    while (true)
    {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y inside the diamond (0 to 4): ";

        if (!(std::cin >> x >> y))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter two numbers.\n";

            continue;
        }

        if (x < 0 || x >= 5 || y < 0 || y >= 5 || (std::abs(x - 2) + std::abs(y - 2) > 2))
        {
            std::cout << "Cell is outside the diamond. Try again.\n";
            continue;
        }

        break;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
