#include "SUS_XO.h"
#include <algorithm>
#include <iostream>
#include <limits>

//=========================================================================================\\

//SUSBoard implementation

// Constructor
SUSBoard::SUSBoard():bgf::Board<char>(3, 3, BLANK){}


// Count all SUS sequences currently on the board
int SUSBoard::count_sus_sequences() const{
    int count = 0;

    // Check all rows
    for (int i = 0; i < 3; i++){
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') count++;
    }

    // Check all columns
    for (int j = 0; j < 3; j++) {
        if (board[0][j] == 'S' && board[1][j] == 'U' && board[2][j] == 'S') count++;
    }

    // Check the main diagonal
    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') count++;

    // Check the other diagonal
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') count++;

    return count;
}


// Update the board after a valid move
bool SUSBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // Check if cell is not outbounds
    if (!in_bounds(x, y)) return false;

    // Check if char is S or U
    if (symbol != 'S' && symbol != 'U') return false;

    // Check if cell is empty
    if (board[x][y] != BLANK) return false;

    // Count sequences before the move
    int before = count_sus_sequences();

    // Apply the move
    board[x][y] = symbol;
    n_moves++;

    // Count sequences after the move
    int after = count_sus_sequences();

    // Calculate new sequences were created
    int new_sequences = after - before;

    // Give the points to the player who made this move
    if (symbol == 'S') s_score += new_sequences;
    else u_score += new_sequences;

    return true;
}


// Return the score of a player with unique symbol
int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') return s_score;
    if (symbol == 'U') return u_score;
    return 0;
}


// Check if a player has won
bool SUSBoard::is_win(const bgf::Player<char>& player) const{

    // Check if game is finished
    if (n_moves != 9) return false;

    // get this player & opponent symbol
    char symbol = player.get_symbol();
    char opponent;
    if (symbol == 'S') opponent = 'U';
    else opponent = 'S';

    // return if his score bigger than opponent (1--> win | 0--> lost or draw)
    return get_score(symbol) > get_score(opponent);
}


// Check if a player has lost
bool SUSBoard::is_lose(const bgf::Player<char>& player) const{

    // Check if game is finished
    if (n_moves != 9) return false;

    // get this player & opponent symbol
    char symbol = player.get_symbol();
    char opponent;
    if (symbol == 'S') opponent = 'U';
    else opponent = 'S';

    // return if his score less than opponent (1--> lost | 0--> win or draw)
    return get_score(symbol) < get_score(opponent);
}


// Check if game ended draw
bool SUSBoard::is_draw(const bgf::Player<char>& player) const{
    return n_moves == 9 && !is_win(player) && !is_lose(player);
}


// Return all empty cells as valid moves
std::vector<bgf::Move<char>>SUSBoard::get_valid_moves(char symbol) const{

    // create an object
    std::vector<bgf::Move<char>> moves;

    // Reject invalid symbols
    if (symbol != 'S' && symbol != 'U') return moves;

    // Search for empty cells
    for (int i = 0; i < rows; i++){
        for (int j = 0; j < columns; j++){
            // using emplace back to improve performance & reduce memory usage
            if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
        }
    }

    return moves;
}

//=========================================================================================\\

// SUSConsoleUI implementation

// Constructor
SUSConsoleUI::SUSConsoleUI(): bgf::ConsoleUI<char>(3){}

// Ask the player to choose S or U
char SUSConsoleUI::choose_symbol(const std::string& player_name){
    char symbol;

    while (true){
        std::cout << player_name<< ", choose your symbol (S/U): ";
        std::cin >> symbol;

        if (symbol == 'S' || symbol == 's') return 'S';
        if (symbol == 'U' || symbol == 'u') return 'U';

        std::cout <<"\n*** Invalid choice, please Choose only S or U ***\n";
    }
}

// Create the two players
std::array<std::shared_ptr<bgf::Player<char>>, 2>SUSConsoleUI::setup_players(){

    // Player 1 chooses S or U
    char symbol1 = choose_symbol("Player 1");

    // Player 2 automatically gets the other symbol
    char symbol2;
    if (symbol1== 'S') symbol2 = 'U';
    else symbol2 = 'S';

        auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
                case bgf::PlayerType::RANDOM:
                    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
                case bgf::PlayerType::AI:
                    return std::make_shared<SUSMinimaxPlayer>(name, symbol);
                case bgf::PlayerType::HUMAN:
                default:
                    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
        };

        return {
            create_player("Player 1", symbol1),
            create_player("Player 2", symbol2)
        };
    }

// Read a move from a human player
std::optional<bgf::Move<char>>SUSConsoleUI::get_human_move(const bgf::Player<char>& player){
    int x, y;

    std::cout << player.get_name()<< " (" << player.get_symbol()<< "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

//=========================================================================================\\

// Smart ai implementation

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol): bgf::Player<char>(name, symbol, bgf::PlayerType::AI){}

// Count SUS sequences in a simulated board
int SUSMinimaxPlayer::count_sequences(const std::vector<std::vector<char>>& sim) const {
    int count = 0;

    // Rows
    for (int i = 0; i < 3; i++) {
        if (sim[i][0] == 'S' && sim[i][1] == 'U' && sim[i][2] == 'S') count++;
    }

    // Columns
    for (int j = 0; j < 3; j++) {
        if (sim[0][j] == 'S' && sim[1][j] == 'U' && sim[2][j] == 'S') count++;
    }

    // Main diagonal
    if (sim[0][0] == 'S' && sim[1][1] == 'U' && sim[2][2] == 'S') count++;

    // Other diagonal
    if (sim[0][2] == 'S' && sim[1][1] == 'U' && sim[2][0] == 'S') count++;

    return count;
}

// Minimax: calculate the best final score difference
int SUSMinimaxPlayer::minimax(
    std::vector<std::vector<char>>& b,
    char current_symbol,
    char ai_symbol,
    int s_score,
    int u_score) const {

    // Check if the board is full (game ended or still playable)
    bool full = true;

    for (int i = 0; i < 3; i++){
        for (int j = 0; j < 3; j++){
            if (b[i][j] == ' '){
                full = false;
                break;
            }
        }

        if (!full) break;
    }

    // compare final scores to see ai +/- rate
    if (full){
        if (ai_symbol == 'S') return s_score - u_score;
        return u_score - s_score;
    }

    // detect which symbol is playing
    bool maximizing = (current_symbol == ai_symbol);

    int best_score = maximizing ? -1000 : 1000;

    // Try every empty cell
    for (int i = 0; i < 3; i++){
        for (int j = 0; j < 3; j++){
            if (b[i][j] != ' ')
                continue;

            int before = count_sequences(b);

            // Simulate the move
            b[i][j] = current_symbol;

            int after = count_sequences(b);
            int new_sequences = after - before;

            int next_s_score = s_score;
            int next_u_score = u_score;

            if (current_symbol == 'S') next_s_score += new_sequences;
            else next_u_score += new_sequences;

            char next_symbol =(current_symbol == 'S') ? 'U' : 'S';

            int result = minimax(b,next_symbol,ai_symbol,next_s_score,next_u_score);

            // Undo simulated move (recursive step)
            b[i][j] = ' ';

            // AI maximizes; opponent minimizes
            if (maximizing) best_score = std::max(best_score, result);
            else best_score = std::min(best_score, result);
        }
    }

    return best_score;
}


// Choose the best move
std::optional<bgf::Move<char>>SUSMinimaxPlayer::choose_move(){

    const bgf::Board<char>* current_board = this->get_board_ptr();

    // check existence of board
    if (current_board == nullptr) return std::nullopt;

    // Copy the current board for simulation
    std::vector<std::vector<char>> simulated_board = current_board->get_board_matrix();

    char ai_symbol = this->get_symbol();

    int s_score = 0;
    int u_score = 0;

    // Recalculate scores from the current board
    // The current game board stores the scores separately,
    // so the AI needs the actual scores from SUSBoard.
    const SUSBoard* sus_board = dynamic_cast<const SUSBoard*>(current_board);

    if (sus_board == nullptr) return std::nullopt;

    s_score = sus_board->get_score('S');
    u_score = sus_board->get_score('U');

    int best_score = -1000;

    std::optional<bgf::Move<char>> best_move;

    // Try every available move
    for (int i = 0; i < 3; i++){
        for (int j = 0; j < 3; j++){
            if (simulated_board[i][j] != ' ') continue;

            int before = count_sequences(simulated_board);

            simulated_board[i][j] = ai_symbol;

            int after = count_sequences(simulated_board);
            int new_sequences = after - before;

            int next_s_score = s_score;
            int next_u_score = u_score;

            if (ai_symbol == 'S') next_s_score += new_sequences;
            else next_u_score += new_sequences;

            char opponent_symbol = (ai_symbol == 'S') ? 'U' : 'S';

            int result = minimax(
                simulated_board,
                opponent_symbol,
                ai_symbol,
                next_s_score,
                next_u_score);

            // Restore the cell
            simulated_board[i][j] = ' ';

            if (!best_move || result > best_score){
                best_score = result;
                best_move = bgf::Move<char>(i, j, ai_symbol);
            }
        }
    }

    return best_move;
}
