#include "Tic_Tac_5x5.h"
using namespace std;

Tic_Tac_5x5::Tic_Tac_5x5() : bgf::Board<char>(5, 5, ' ') {
}

bool Tic_Tac_5x5::update_board(const bgf::Move<char> &move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != blank_symbol) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

void Tic_Tac_5x5::count_both(int &cx, int &co) const {
    const auto &b = board;
    auto count_symbol = [&](char sym, int &cnt) {
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (b[i][j] == sym && b[i][j + 1] == sym && b[i][j + 2] == sym) cnt++;
                if (b[j][i] == sym && b[j + 1][i] == sym && b[j + 2][i] == sym) cnt++;
            }
        }
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (b[i][j] == sym && b[i + 1][j + 1] == sym && b[i + 2][j + 2] == sym) cnt++;
                if (b[i][j + 2] == sym && b[i + 1][j + 1] == sym && b[i + 2][j] == sym) cnt++;
            }
        }
    };

    cx = 0;
    co = 0;
    count_symbol('X', cx);
    count_symbol('x', cx);
    count_symbol('O', co);
    count_symbol('o', co);
}

bool Tic_Tac_5x5::is_win(const bgf::Player<char> &player) const {
    if (n_moves < 24) return false;
    int cx, co;
    count_both(cx, co);

    char s = player.get_symbol();
    if (s == 'X' || s == 'x') return cx > co;
    if (s == 'O' || s == 'o') return co > cx;
    return false;
}

bool Tic_Tac_5x5::is_lose(const bgf::Player<char> &player) const {
    if (n_moves < 24) return false;
    int cx, co;
    count_both(cx, co);

    char s = player.get_symbol();
    if (s == 'X' || s == 'x') return cx < co;
    if (s == 'O' || s == 'o') return co < cx;
    return false;
}

bool Tic_Tac_5x5::is_draw(const bgf::Player<char> &player) const {
    if (n_moves < 24) return false;
    int cx, co;
    count_both(cx, co);
    return cx == co;
}

bool Tic_Tac_5x5::is_board_full() const {
    return n_moves == 24;
}
bool Tic_Tac_5x5::undo_move(const bgf::Move<char> &move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == blank_symbol) {
        return false;
    }

    board[x][y] = blank_symbol;
    --n_moves;
    return true;
}


unique_ptr<bgf::Board<char> > Tic_Tac_5x5::clone() const {
    return std::make_unique<Tic_Tac_5x5>(*this);
}



vector<bgf::Move<char> > Tic_Tac_5x5::get_valid_moves(char sumbol) const {
    vector<bgf::Move<char> > valid_moves;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == blank_symbol) {
                valid_moves.push_back(bgf::Move<char>(i, j, sumbol));
            }
        }
    }
    return valid_moves;
}

std::optional<bgf::Move<char> > Tic_Tac_5x5::get_last_move() const {
    if (used_words.empty()) {
        return std::nullopt;
    } else {
        return used_words.back();
    }
}


const std::vector<bgf::Move<char> > &Tic_Tac_5x5::get_move_history() const {
    return used_words;
}

// ConsoleUI
tictoe5in5ConsleUI::tictoe5in5ConsleUI()
    : bgf::ConsoleUI<char>(5) {
}

std::array<std::shared_ptr<bgf::Player<char> >, 2> tictoe5in5ConsleUI::setup_players() {
    auto create_player = [this](const std::string &label, char symbol) -> std::shared_ptr<bgf::Player<char> > {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char> >(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<TicTacToe5AIPlayer>(name, symbol, 3);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char> >(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char> > tictoe5in5ConsleUI::get_human_move(const bgf::Player<char> &player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// AI
TicTacToe5AIPlayer::TicTacToe5AIPlayer(std::string name, char symbol, int depth)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(depth) {}

char TicTacToe5AIPlayer::get_opponent_symbol() const {
    return (symbol == 'X' || symbol == 'x') ? 'O' : 'X';
}

int TicTacToe5AIPlayer::evaluate_board(const bgf::Board<char>& board_ref) const {
    const auto& b = board_ref.get_board_matrix();
    int ai_score = 0;
    int opp_score = 0;

    auto count_for = [&](char sym, int &cnt) {
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (b[i][j] == sym && b[i][j + 1] == sym && b[i][j + 2] == sym) cnt++;
                if (b[j][i] == sym && b[j + 1][i] == sym && b[j + 2][i] == sym) cnt++;
            }
        }
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (b[i][j] == sym && b[i + 1][j + 1] == sym && b[i + 2][j + 2] == sym) cnt++;
                if (b[i][j + 2] == sym && b[i + 1][j + 1] == sym && b[i + 2][j] == sym) cnt++;
            }
        }

        if ((b[0][2] == sym && b[1][1] == sym && b[2][0] == sym) ||
            (b[2][4] == sym && b[3][3] == sym && b[4][2] == sym)) cnt++;
        if ((b[0][3] == sym && b[1][2] == sym && b[2][1] == sym && b[3][0] == sym) ||
            (b[1][4] == sym && b[2][3] == sym && b[3][2] == sym && b[4][1] == sym)) cnt++;
        if (b[0][4] == sym && b[1][3] == sym && b[2][2] == sym && b[3][1] == sym && b[4][0] == sym) cnt++;

        if ((b[2][0] == sym && b[3][1] == sym && b[4][2] == sym) ||
            (b[0][2] == sym && b[1][3] == sym && b[2][4] == sym)) cnt++;
        if ((b[1][0] == sym && b[2][1] == sym && b[3][2] == sym && b[4][3] == sym) ||
            (b[0][1] == sym && b[1][2] == sym && b[2][3] == sym && b[3][4] == sym)) cnt++;
        if (b[0][0] == sym && b[1][1] == sym && b[2][2] == sym && b[3][3] == sym && b[4][4] == sym) cnt++;
    };

    char opp = get_opponent_symbol();
    count_for(symbol, ai_score);
    count_for(opp, opp_score);

    int center_bonus = 0;
    if (b[2][2] == symbol) center_bonus += 2;
    else if (b[2][2] == opp) center_bonus -= 2;

    return (ai_score - opp_score) * 10 + center_bonus;
}

int TicTacToe5AIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (depth == 0 || sim_board.get_n_moves() >= 24)  {
        return evaluate_board(sim_board);
    }

    char current_sym = is_maximizing ? symbol : get_opponent_symbol();
    auto moves = sim_board.get_valid_moves(current_sym);

    if (moves.empty()) {
        return evaluate_board(sim_board);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& mv : moves) {
            sim_board.update_board(mv);
            int val = minimax(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(mv);

            if (val > best) best = val;
            if (best > alpha) alpha = best;
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& mv : moves) {
            sim_board.update_board(mv);
            int val = minimax(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(mv);

            if (val < best) best = val;
            if (best < beta) beta = best;
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> TicTacToe5AIPlayer::choose_move() {
    const bgf::Board<char>* original = get_board_ptr();
    if (!original) return std::nullopt;

    auto cloned = original->clone();
    if (!cloned) return std::nullopt;

    auto moves = cloned->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int empty_cells = static_cast<int>(moves.size());
    int adaptive_depth = (empty_cells > 16) ? 2 : ((empty_cells > 9) ? 3 : 4);

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();

    for (const auto& mv : moves) {
        cloned->update_board(mv);
        int score = minimax(*cloned, adaptive_depth - 1,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(),
                            false);
        cloned->undo_move(mv);

        if (score > best_score) {
            best_score = score;
            best_move = mv;
        }
    }

    return best_move;
}