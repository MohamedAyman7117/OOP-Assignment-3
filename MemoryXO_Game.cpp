#include "MemoryXO_Game.h"
#include <algorithm>
#include <limits>
#include <utility>

///////////////////////////////////MOHAMED PART////////////////////////////////////

// make default constructor with width 3x3
MemoryConsoleUI :: MemoryConsoleUI() : bgf::ConsoleUI<char>(3) {}

// setup players & symbols
std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<MemoryMinimaxPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Get human moves
std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

///////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////// Nour Part//////////////////////////////////

MemoryBoard :: MemoryBoard() :bgf::Board<char>(3,3,' ') {}


bool MemoryBoard::update_board(const bgf::Move<char> &move) {

int x=move.get_x();
int y=move.get_y();
int symbol = move.get_symbol();

    if (in_bounds(x,y) and (symbol=='O' or symbol=='X') and board[x][y]==BLANK ) {
        board[x][y] = symbol;
        n_moves++;
        move_history.push_back(move);
        return true;
    }
    return false;


}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (move_history.empty() || !in_bounds(x, y)) return false;

    const bgf::Move<char>& last_move = move_history.back();

    if (last_move.get_x() != x || last_move.get_y() != y || last_move.get_symbol() != symbol)return false;
    // make it undo
    board[x][y] = BLANK;
    --n_moves;
    move_history.pop_back();

    return true;
}

bool MemoryBoard::is_board_full() const {
    return n_moves==9;
}
std::optional<bgf::Move<char>>MemoryBoard::get_last_move() const {
    if (move_history.empty()) {
        return std::nullopt;
    }
    else {
        return   move_history.back();
    }
}
const std::vector<bgf::Move<char> > &MemoryBoard::get_move_history() const {
    return move_history;
}
///////////////////////////////////////////////////////////////////////////////////////
///
///////////////////////////////////AHMED SAMEH PART////////////////////////////////////

MemoryMinimaxPlayer::MemoryMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char MemoryMinimaxPlayer::opponent_symbol() const
{
    return (get_symbol() == 'X') ? 'O' : 'X';
}

int MemoryMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const
{
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(*this))
        return 10 - depth;
    if (sim_board.is_win(opponent))
        return depth - 10;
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

std::optional<bgf::Move<char>> MemoryMinimaxPlayer::choose_move()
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

///////////////////////////////////////////////////////////////////////////////////