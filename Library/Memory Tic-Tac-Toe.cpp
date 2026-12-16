
#include "Memory Tic-Tac-Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== MemoryTicTacToeBoard ====================

MemoryTicTacToeBoard::MemoryTicTacToeBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MemoryTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MemoryTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MemoryTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool MemoryTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> MemoryTicTacToeBoard::clone() const {
    return std::make_unique<MemoryTicTacToeBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

MemoryTicTacToeMinimaxPlayer::MemoryTicTacToeMinimaxPlayer(
    std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char MemoryTicTacToeMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int MemoryTicTacToeMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board, int depth, int alpha, int beta,
    bool maximizing) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe(
        "Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opponent_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    char mover = maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);

    if (maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        if (!sim_board.update_board(move)) continue;
        int score = minimax(sim_board, depth + 1, alpha, beta, true);
        sim_board.undo_move(move);
        best_score = std::min(best_score, score);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>>
MemoryTicTacToeMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, 0, alpha,
                            std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

std::vector<std::vector<char>> MemoryTicTacToeBoard::get_display_matrix() const {

std::vector<std::vector<char>> NewBoard = board ;
 for (int i = 0 ; i < rows ; i++){
for (int j = 0 ; j < columns ; j++) {

   if (NewBoard[i][j] != BLANK){

    NewBoard[i][j] = Hidden ;
   }

}

 }
 return NewBoard ;


}

// ==================== MemoryTicTacToeConsoleUI ====================

MemoryTicTacToeConsoleUI::MemoryTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        std::cout << "Choose " << label << " type:\n"
                  << "1. Human\n"
                  << "2. Random Computer\n> ";
        int choice = 1;
        while (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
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
