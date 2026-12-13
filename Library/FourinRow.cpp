
#include "FourinRow.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FourinRowBoard ====================

FourinRowBoard::FourinRowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourinRowBoard::update_board(const bgf::Move<char>& move) {
   
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(0, y) || board[0][y] != BLANK) {
        return false;
    }
    for(int x = rows-1 ; x >= 0 ; x--){
     if (board[x][y] == BLANK){
        board[x][y] = sym ;
         ++n_moves;
    return true;
}
}
    return false;
}

bool FourinRowBoard::undo_move(const bgf::Move<char>& move) {
    int y = move.get_y();
    

    if (!in_bounds(0, y)) {
        return false;
    }

  for(int x = 0 ; x < rows ; x++){
     if (board[x][y] != BLANK){
        board[x][y] = BLANK ;
         --n_moves;
    return true;
}
}
    return false;;
}

bool FourinRowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int r = 0; r <= rows-4; ++r) {

        for (int c = 0; c <= columns-4; ++c){

    if (board[r][c] == s && board[r+1][c+1] == s && board[r+2][c+2] == s && board[r+3][c+3] == s ){
        return true ;
    }
    
     }
    }
    for (int r = 0; r <= rows-4; ++r) {

        for (int c = 0; c < columns; ++c){

    if (board[r][c] == s && board[r+1][c] == s && board[r+2][c] == s && board[r+3][c] == s ){
        return true ;
    }
    
     }
    }
   
     for (int r = 0; r < rows; ++r) {

        for (int c = 0; c <= columns-4; ++c){

    if (board[r][c] == s && board[r][c+1] == s && board[r][c+2] == s && board[r][c+3] == s ){
        return true ;
    }
}
}       

    for (int r = 3; r < rows; ++r) {

        for (int c = 0; c <= columns-4; ++c){

    if (board[r][c] == s && board[r-1][c+1] == s && board[r-2][c+2] == s && board[r-3][c+3] == s ){
        return true ;
    }
        }
    }
  return false ;
    
}

bool FourinRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourinRowBoard::clone() const {
    return std::make_unique<FourinRowBoard>(*this);
}

std::vector<bgf::Move<char>> FourinRowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);

         int col_order[7] ={3 , 2 , 4 , 1 , 5 ,0 ,6 } ;  
        for (int j : col_order) {
            if (board[0][j] == BLANK) {
                moves.emplace_back(0, j, symbol);
            }
        }
    return moves;
}

// ==================== FourinRowMinimaxPlayer ====================

FourinRowMinimaxPlayer::FourinRowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourinRowMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourinRowMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)  || depth >= 5 ) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}
 
std::optional<bgf::Move<char>> FourinRowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourinRowConsoleUI ====================

FourinRowConsoleUI::FourinRowConsoleUI()
    : bgf::ConsoleUI<char>(7) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourinRowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourinRowMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourinRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int  y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> y) || y < 0 || y > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter column number between 0 and 6: ";
    }

    return bgf::Move<char>(0 ,y, player.get_symbol());
}
