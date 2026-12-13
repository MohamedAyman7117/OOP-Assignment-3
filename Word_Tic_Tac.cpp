#include "Word_Tic_Tac.h"
using namespace std;

Word_Tic_Tac::Word_Tic_Tac() : bgf::Board<char>(3, 3, '.') {
    load_dictionary("dic.txt");
    if (dictionary_words.empty())
        cout << "Warning: dictionary not loaded ";
}


void Word_Tic_Tac::load_dictionary(const string &filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return;
    }
    string line;
    while (getline(file, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
            line.pop_back();
        }

        if (line.length() != 3) continue;
        bool ok = true;
        for (char &c: line) {
            if (!isalpha(char(c))) {
                ok = false;
                break;
            }
            c = (toupper(char(c)));
        }

        if (ok) dictionary_words.insert(line);
    }

    !dictionary_words.empty();
}

bool Word_Tic_Tac::is_valid_word(const std::string &w) const {
    if (w.length() != 3) return false;
    string new_word = w;
    for (char &c: new_word) c = toupper(c);
    return dictionary_words.count(new_word) > 0;
}

bool Word_Tic_Tac::update_board(const bgf::Move<char> &move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();


    if (in_bounds(x, y) and board[x][y] == blank_symbol and isalpha(symbol)) {
        symbol = static_cast<char>(toupper((symbol)));
        board[x][y] = symbol;
        My_word.push_back(bgf::Move<char>(x, y, symbol));
        n_moves++;

        return true;
    }

    return false;
}


bool Word_Tic_Tac::is_win(const bgf::Player<char> &player) const {
    // rows and columns

    for (int i = 0; i < 3; i++) {
        string rowes;
        rowes += board[i][0];
        rowes += board[i][1];
        rowes += board[i][2];
        if (is_valid_word(rowes)) return true;

        string column;
        column += board[0][i];
        column += board[1][i];
        column += board[2][i];
        if (is_valid_word(column)) return true;
    }

    // diagonal

    string d1;
    d1 += board[0][0];
    d1 += board[1][1];
    d1 += board[2][2];
    if (is_valid_word(d1)) return true;

    string d2;
    d2 += board[0][2];
    d2 += board[1][1];
    d2 += board[2][0];
    if (is_valid_word(d2)) return true;


    return false;
}

bool Word_Tic_Tac::is_draw(const bgf::Player<char> &player) const {
    return is_board_full() and !is_win(player);
}

bool Word_Tic_Tac::is_board_full() const {
    return n_moves == 9;
}

std::unique_ptr<bgf::Board<char> > Word_Tic_Tac::clone() const {
    return std::make_unique<Word_Tic_Tac>(*this);
}


vector<bgf::Move<char> > Word_Tic_Tac::get_valid_moves(char symbol) const {
    vector<bgf::Move<char> > check_moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == blank_symbol)
                for (char c = 'A'; c <= 'Z'; c++)check_moves.push_back(bgf::Move<char>(i, j, c));
        }
    }
    return check_moves;
}


std::optional<bgf::Move<char> > Word_Tic_Tac::get_last_move() const {
    if (My_word.empty()) {
        return std::nullopt;
    } else {
        return My_word.back();
    }
}


const std::vector<bgf::Move<char> > &Word_Tic_Tac::get_move_history() const {
    return My_word;
}

bool Word_Tic_Tac::undo_move(const bgf::Move<char> &move) {
    int x = move.get_x();

    int y = move.get_y();

    char symbol = move.get_symbol();
    // check if there isn't last move or it is outbound
    if (My_word.empty() || !in_bounds(x, y)) return false;
    // make variable takes the last move
    const bgf::Move<char> &last_move = My_word.back();
    // make sure that its the last move

    if (last_move.get_symbol() != symbol || last_move.get_x() != x || last_move.get_y() != y) return false;


    board[x][y] = blank_symbol;

    --n_moves;

    used_words.erase(symbol);

    My_word.pop_back();

    if (!move_owners.empty()) {
        move_owners.pop_back();
    }

    return true;
}


bool Word_Tic_Tac::is_char_available(char w) const {
    if (isalpha(w)) {
        return true;
    }

    return false;
}


std::vector<char> Word_Tic_Tac::get_available_char(char word) const {
    vector<char> available_chars;

    for (char c = 'A'; c <= 'Z'; c++) {
        if (is_char_available(c)) available_chars.push_back(c);
    }

    return available_chars;
}

// ConsoleUI

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {
}


void WordConsoleUI::display_board_matrix(const std::vector<std::vector<char> > &matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;
    int rows = (matrix.size());
    int cols = (matrix[0].size());
    std::cout << "\n     ";
    for (int j = 0; j < cols; ++j) {
        std::cout << " " << j << "  ";
    }
    std::cout << "\n    " << std::string(cols * 4 - 1, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << "  " << i << " |";
        for (int j = 0; j < cols; ++j) {
            std::cout << " " << matrix[i][j] << " |";
        }
        std::cout << "\n    " << std::string(cols * 4 - 1, '-') << "\n";
    }
    std::cout << std::endl;
}


std::array<std::shared_ptr<bgf::Player<char> >, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string &label, char symbol)

        -> shared_ptr<bgf::Player<char> > {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);


        switch (type) {
            case bgf::PlayerType::RANDOM:
            case bgf::PlayerType::AI:
                return std::make_shared<bgf::RandomPlayer<char> >(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:

                return std::make_shared<bgf::Player<char> >(name, symbol, bgf::PlayerType::HUMAN);
        }
    };


    return {

        create_player("Player 1", '1'),

        create_player("Player 2", '2')

    };
}


std::optional<bgf::Move<char> > WordConsoleUI::get_human_move(const bgf::Player<char> &player) {
    cout << endl << player.get_name();

    int x, y;
    char letter;
    cout << endl << "Enter row (0-2), column (0-2), and letter: ";
    while (!(std::cin >> x >> y >> letter)
           || x < 0 || x > 2 || y < 0 || y > 2
           || !isalpha((letter))) {
        cin.clear();
        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        cout << "Invalid input. Enter row (0-2), column (0-2), and letter: ";
    }
    letter = (std::toupper((letter)));
    return bgf::Move<char>(x, y, letter);
}

bool Word_Tic_Tac::would_win_with(int x, int y, char letter) const {
    if (!in_bounds(x, y) || board[x][y] != blank_symbol || !std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));

    {
        std::string line;
        for (int j = 0; j < 3; ++j) {
            char ch = (j == y) ? sym : board[x][j];
            if (ch == blank_symbol) {
                line.clear();
                break;
            }
            line += ch;
        }
        if (!line.empty() && is_valid_word(line)) return true;
    }

    {
        std::string line;
        for (int i = 0; i < 3; ++i) {
            char ch = (i == x) ? sym : board[i][y];
            if (ch == blank_symbol) {
                line.clear();
                break;
            }
            line += ch;
        }
        if (!line.empty() && is_valid_word(line)) return true;
    }

    if (x == y) {
        std::string line;
        for (int i = 0; i < 3; ++i) {
            char ch = (i == x) ? sym : board[i][i];
            if (ch == blank_symbol) {
                line.clear();
                break;
            }
            line += ch;
        }
        if (!line.empty() && is_valid_word(line)) return true;
    }

    if (x + y == 2) {
        std::string line;
        for (int i = 0; i < 3; ++i) {
            int j = 2 - i;
            char ch = (i == x && j == y) ? sym : board[i][j];
            if (ch == blank_symbol) {
                line.clear();
                break;
            }
            line += ch;
        }
        if (!line.empty() && is_valid_word(line)) return true;
    }

    return false;
}


// ai

WordAIPlayer::WordAIPlayer(const std::string &name, char symbol, int depth)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(depth) {
}

std::vector<char> WordAIPlayer::candidate_letters_for_cell(const Word_Tic_Tac &board_ref, int r, int c) const {
    const auto &dict = board_ref.get_dictionary();
    char blank = board_ref.get_blank_symbol();
    std::set<char> candidates;

    auto collect_from_line = [&](const std::array<std::pair<int, int>, 3> &cells) {
        int target_pos = -1;
        std::string pattern = "...";
        int filled_count = 0;

        for (int idx = 0; idx < 3; ++idx) {
            int rr = cells[idx].first;
            int cc = cells[idx].second;
            if (rr == r && cc == c) target_pos = idx;
            char val = board_ref.get_cell(rr, cc);
            if (val != blank) {
                pattern[idx] = val;
                ++filled_count;
            }
        }
        if (target_pos == -1) return;
        if (filled_count == 1) {
            for (char ch: {'A', 'E', 'I', 'O', 'U', 'S', 'T', 'R', 'N', 'L', 'D', 'M', 'C', 'B', 'P', 'H'}) {
                candidates.insert(ch);
            }
            return;
        }

        if (filled_count == 2) {
            for (const auto &w_str: dict) {
                if (w_str.size() != 3) continue;
                bool match = true;
                for (int idx = 0; idx < 3; ++idx) {
                    if (idx != target_pos && pattern[idx] != blank && w_str[idx] != pattern[idx]) {
                        match = false;
                        break;
                    }
                }
                if (match) {
                    candidates.insert(w_str[target_pos]);
                }
            }
        }
    };

    collect_from_line({{{r, 0}, {r, 1}, {r, 2}}});
    collect_from_line({{{0, c}, {1, c}, {2, c}}});
    if (r == c) collect_from_line({{{0, 0}, {1, 1}, {2, 2}}});
    if (r + c == 2) collect_from_line({{{0, 2}, {1, 1}, {2, 0}}});
    if (candidates.empty()) {
        return {'A', 'E', 'I', 'O', 'S', 'T', 'R', 'N', 'C', 'D', 'L', 'M', 'P', 'B'};
    }
    return std::vector<char>(candidates.begin(), candidates.end());
}


int WordAIPlayer::evaluate_board(const Word_Tic_Tac &board_ref, int depth, bool is_ai_turn) const {
    const auto &dict = board_ref.get_dictionary();
    char blank = board_ref.get_blank_symbol();
    int score = 0;

    auto eval_line = [&](char a, char b, char c) {
        int filled = (a != blank) + (b != blank) + (c != blank);
        if (filled < 2) return;

        if (filled == 3) {
            std::string s;
            s += a;
            s += b;
            s += c;
            if (board_ref.is_valid_word(s)) {
                score += is_ai_turn ? -(1000 + depth * 50) : (1000 + depth * 50);
            }
            return;
        }

        int completions = 0;
        for (const auto &w_str: dict) {
            if (w_str.size() != 3) continue;
            if ((a == blank || a == w_str[0]) &&
                (b == blank || b == w_str[1]) &&
                (c == blank || c == w_str[2])) {
                ++completions;
            }
        }
        if (completions > 0) {
            score += is_ai_turn ? -(completions * 15) : (completions * 15);
        }
    };

    for (int i = 0; i < 3; ++i) {
        eval_line(board_ref.get_cell(i, 0), board_ref.get_cell(i, 1), board_ref.get_cell(i, 2));
        eval_line(board_ref.get_cell(0, i), board_ref.get_cell(1, i), board_ref.get_cell(2, i));
    }
    eval_line(board_ref.get_cell(0, 0), board_ref.get_cell(1, 1), board_ref.get_cell(2, 2));
    eval_line(board_ref.get_cell(0, 2), board_ref.get_cell(1, 1), board_ref.get_cell(2, 0));

    return score;
}

int WordAIPlayer::minimax(Word_Tic_Tac &board_ref, int depth, int alpha, int beta, bool maximizing_player,
                          int &nodes_visited) const {
    const int NODE_LIMIT = 25000;
    if (++nodes_visited >= NODE_LIMIT || depth == 0 || board_ref.is_board_full()) {
        return evaluate_board(board_ref, depth, maximizing_player);
    }

    char blank = board_ref.get_blank_symbol();

    if (maximizing_player) {
        int best = std::numeric_limits<int>::min();
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (board_ref.get_cell(r, c) != blank) continue;
                for (char ch: candidate_letters_for_cell(board_ref, r, c)) {
                    if (board_ref.would_win_with(r, c, ch)) {
                        return 10000 + depth * 100;
                    }
                    bgf::Move<char> mv(r, c, ch);
                    if (!board_ref.update_board(mv)) continue;

                    int val = minimax(board_ref, depth - 1, alpha, beta, false, nodes_visited);
                    board_ref.undo_move(mv);

                    if (val > best) best = val;
                    if (best > alpha) alpha = best;
                    if (beta <= alpha) return best;
                }
            }
        }
        return (best == std::numeric_limits<int>::min()) ? 0 : best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (board_ref.get_cell(r, c) != blank) continue;
                for (char ch: candidate_letters_for_cell(board_ref, r, c)) {
                    if (board_ref.would_win_with(r, c, ch)) {
                        return -(10000 + depth * 100);
                    }
                    bgf::Move<char> mv(r, c, ch);
                    if (!board_ref.update_board(mv)) continue;

                    int val = minimax(board_ref, depth - 1, alpha, beta, true, nodes_visited);
                    board_ref.undo_move(mv);

                    if (val < best) best = val;
                    if (best < beta) beta = best;
                    if (beta <= alpha) return best;
                }
            }
        }
        return (best == std::numeric_limits<int>::max()) ? 0 : best;
    }
}

bgf::Move<char> WordAIPlayer::choose_best_move(const Word_Tic_Tac &current_board) const {
    char blank = current_board.get_blank_symbol();
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (current_board.get_cell(r, c) != blank) continue;
            for (char ch: candidate_letters_for_cell(current_board, r, c)) {
                if (current_board.would_win_with(r, c, ch)) {
                    return bgf::Move<char>(r, c, ch);
                }
            }
        }
    }
    auto cloned_ptr = current_board.clone();
    auto *sim_board = dynamic_cast<Word_Tic_Tac *>(cloned_ptr.get());
    if (!sim_board) {
        auto valid = current_board.get_valid_moves(get_symbol());
        return valid.empty() ? bgf::Move<char>(0, 0, 'A') : valid.front();
    }

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move(0, 0, 'E');
    bool found_any = false;
    int nodes_visited = 0;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (sim_board->get_cell(r, c) != blank) continue;
            for (char ch: candidate_letters_for_cell(*sim_board, r, c)) {
                bgf::Move<char> mv(r, c, ch);
                if (!sim_board->update_board(mv)) continue;

                int score = minimax(*sim_board, max_depth - 1,
                                    std::numeric_limits<int>::min(),
                                    std::numeric_limits<int>::max(),
                                    false, nodes_visited);
                sim_board->undo_move(mv);

                if (!found_any || score > best_score) {
                    best_score = score;
                    best_move = mv;
                    found_any = true;
                }
            }
        }
    }

    if (!found_any) {
        auto valid = current_board.get_valid_moves(get_symbol());
        return valid.empty() ? bgf::Move<char>(0, 0, 'A') : valid.front();
    }
    return best_move;
}
