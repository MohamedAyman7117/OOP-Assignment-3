#ifndef OOP_ASSIGNMENT_3_WORD_TIC_TAC_H
#define OOP_ASSIGNMENT_3_WORD_TIC_TAC_H
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include <fstream>
#include <unordered_map>
#include <cctype>
#include <ostream>
using namespace std;
/*
Word Tic-tac-toe
1- Introduction: A version where players place letters on the board to form valid three-letter words.
2- Board: A 3x3 grid.
3-Rules: Players take turns placing one letter on the board, attempting to form a valid word. Players can
build upon letters already on the board.
4-Winning Condition: The first player to form a valid three-letter word horizontally, vertically, or diagonally
wins. The game is a draw if the board is filled without a valid word being formed.
*/


class Word_Tic_Tac : public bgf::Board<char> {
private:
    unordered_set<string> dictionary_words;
    char blank_symbol = '.';
    std::vector<int> move_owners;
    std::set<int> used_words;
    vector<bgf::Move<char> > My_word;

public:
    Word_Tic_Tac();

    void load_dictionary(const std::string &filename);
    bool is_valid_word(const std::string &w) const;
    std::unique_ptr<bgf::Board<char> > clone() const override;
    bool update_board(const bgf::Move<char> &move) override;
    bool is_draw(const bgf::Player<char> &player) const override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_board_full() const;
    std::optional<bgf::Move<char> > get_last_move() const;

    const std::vector<bgf::Move<char> > &get_move_history() const;

    vector<bgf::Move<char> > get_valid_moves(char symbol) const override;

    bool undo_move(const bgf::Move<char> &move) override;

    bool is_char_available(char w) const;

    std::vector<char> get_available_char(char word) const;

    const std::unordered_set<std::string> &get_dictionary() const { return dictionary_words; }
    char get_blank_symbol() const { return blank_symbol; }

    bool would_win_with(int x, int y, char letter) const;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char> > &matrix) const override;

    std::array<std::shared_ptr<bgf::Player<char> >, 2> setup_players() override;

    std::optional<bgf::Move<char> > get_human_move(const bgf::Player<char> &player) override;
};


class WordAIPlayer : public bgf::Player<char> {
private:
    int max_depth;

    std::vector<char> candidate_letters_for_cell(const Word_Tic_Tac &board_ref, int r, int c) const;

    int evaluate_board(const Word_Tic_Tac &board_ref, int depth, bool is_ai_turn) const;

    int minimax(Word_Tic_Tac &board_ref, int depth, int alpha, int beta, bool maximizing_player,
                int &nodes_visited) const;

public:
    WordAIPlayer(const std::string &name, char symbol, int depth = 3);

    bgf::Move<char> choose_best_move(const Word_Tic_Tac &current_board) const;
};
#endif //OOP_ASSIGNMENT_3_WORD_TIC_TAC_H
