#include "Diamond_Tic_Tac_Toe.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== Constants ====================

static const int BOARD_SIZE = 7;
static const int BOARD_CENTER = 3;
static const int DIAMOND_RADIUS = 3;

// horizontal, vertical, diagonal, anti-diagonal
static const int DX[4] = { 0, 1, 1, 1 };
static const int DY[4] = { 1, 0, 1, -1 };

// ==================== DiamondTicTacToeBoard ====================

DiamondTicTacToeBoard::DiamondTicTacToeBoard()
    : bgf::Board<char>(BOARD_SIZE, BOARD_SIZE, INVALID) {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        for (int j = 0; j < BOARD_SIZE; ++j) {
            if (is_valid_cell(i, j)) {
                board[i][j] = BLANK;
            }
        }
    }
}

// a cell is inside the diamond if its distance from the center is at most 3
bool DiamondTicTacToeBoard::is_valid_cell(int row, int column) const {
    return std::abs(row - BOARD_CENTER) + std::abs(column - BOARD_CENTER) <= DIAMOND_RADIUS;
}

bool DiamondTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !is_valid_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_valid_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// checks if the player has a line of the given length
// and saves the directions where a line was found
bool DiamondTicTacToeBoard::has_complete_line(char symbol, int length,
    std::vector<std::pair<int, int>>& directions) const {
    directions.clear();

    for (int d = 0; d < 4; ++d) {
        bool found = false;

        for (int i = 0; i < BOARD_SIZE && !found; ++i) {
            for (int j = 0; j < BOARD_SIZE && !found; ++j) {
                bool complete = true;

                for (int k = 0; k < length; ++k) {
                    int r = i + k * DX[d];
                    int c = j + k * DY[d];

                    if (!in_bounds(r, c) || !is_valid_cell(r, c) || board[r][c] != symbol) {
                        complete = false;
                        break;
                    }
                }

                if (complete) {
                    found = true;
                }
            }
        }

        if (found) {
            directions.emplace_back(DX[d], DY[d]);
        }
    }

    return !directions.empty();
}

// win = a line of 3 and a line of 4 in two different directions
bool DiamondTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    std::vector<std::pair<int, int>> dirs3;
    std::vector<std::pair<int, int>> dirs4;

    if (!has_complete_line(s, 3, dirs3) || !has_complete_line(s, 4, dirs4)) {
        return false;
    }

    for (const auto& d3 : dirs3) {
        for (const auto& d4 : dirs4) {
            if (d3 != d4) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty() && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondTicTacToeBoard::clone() const {
    return std::make_unique<DiamondTicTacToeBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (is_valid_cell(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondTicTacToeMinimaxPlayer ====================

DiamondTicTacToeMinimaxPlayer::DiamondTicTacToeMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondTicTacToeMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// The board is big so we can't search until the end of the game.
// When the depth finishes we estimate the position:
// every line (of 3 or 4) that only one player is using gives him points.
int DiamondTicTacToeMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const auto& matrix = sim_board.get_board_matrix();
    char opp = opponent_symbol();
    int my_score = 0;
    int opp_score = 0;

    for (int d = 0; d < 4; ++d) {
        for (int length = 3; length <= 4; ++length) {
            for (int i = 0; i < BOARD_SIZE; ++i) {
                for (int j = 0; j < BOARD_SIZE; ++j) {
                    int mine = 0;
                    int theirs = 0;
                    bool valid = true;

                    for (int k = 0; k < length; ++k) {
                        int r = i + k * DX[d];
                        int c = j + k * DY[d];

                        if (r < 0 || r >= BOARD_SIZE || c < 0 || c >= BOARD_SIZE || matrix[r][c] == '#') {
                            valid = false;
                            break;
                        }

                        if (matrix[r][c] == this->symbol) ++mine;
                        else if (matrix[r][c] == opp) ++theirs;
                    }

                    // outside the board, or blocked by both players
                    if (!valid || (mine > 0 && theirs > 0)) {
                        continue;
                    }

                    my_score += mine * mine * (length - 1);
                    opp_score += theirs * theirs * (length - 1);
                }
            }
        }
    }

    return my_score - opp_score;
}

int DiamondTicTacToeMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
    int alpha, int beta, bool maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 + depth;
    if (sim_board.is_win(opp_probe)) return -10000 - depth;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth == 0) return evaluate(sim_board);

    if (maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth - 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth - 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> DiamondTicTacToeMinimaxPlayer::choose_move() {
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
        int score = minimax(*sim_board, SEARCH_DEPTH - 1,
            std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== DiamondTicTacToeConsoleUI ====================

DiamondTicTacToeConsoleUI::DiamondTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondTicTacToeMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (valid diamond cells): ";

    while (!(std::cin >> x >> y) || x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE ||
        std::abs(x - BOARD_CENTER) + std::abs(y - BOARD_CENTER) > DIAMOND_RADIUS) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid diamond cell. Try again: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
