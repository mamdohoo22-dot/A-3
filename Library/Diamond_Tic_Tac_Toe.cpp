#include "Diamond_Tic_Tac_Toe.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
    constexpr std::pair<int, int> DIRECTIONS[] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };
}

DiamondTicTacToeBoard::DiamondTicTacToeBoard()
    : bgf::Board<char>(5, 5, INVALID) {
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 5; ++column) {
            if (is_valid_cell(row, column)) {
                board[row][column] = BLANK;
            }
        }
    }
}

bool DiamondTicTacToeBoard::is_valid_cell(int row, int column) const {
    return std::abs(row - 2) + std::abs(column - 2) <= 2;
}

bool DiamondTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) ||
        !is_valid_cell(row, column) ||
        board[row][column] != BLANK) {
        return false;
    }

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) ||
        !is_valid_cell(row, column) ||
        board[row][column] == BLANK) {
        return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    return true;
}

bool DiamondTicTacToeBoard::has_complete_line(
    char symbol, int length,
    std::vector<std::pair<int, int>>& directions) const {
    directions.clear();

    for (const auto& dir : DIRECTIONS) {
        for (int row = 0; row < 5; ++row) {
            for (int column = 0; column < 5; ++column) {
                bool complete = true;
                for (int index = 0; index < length; ++index) {
                    int next_row = row + index * dir.first;
                    int next_column = column + index * dir.second;

                    if (!in_bounds(next_row, next_column) ||
                        !is_valid_cell(next_row, next_column) ||
                        board[next_row][next_column] != symbol) {
                        complete = false;
                        break;
                    }
                }

                if (complete) {
                    if (std::find(directions.begin(), directions.end(), dir) ==
                        directions.end()) {
                        directions.push_back(dir);
                    }
                }
            }
        }
    }
    return !directions.empty();
}

bool DiamondTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();
    std::vector<std::pair<int, int>> three_directions;
    std::vector<std::pair<int, int>> four_directions;

    bool has_three = has_complete_line(symbol, 3, three_directions);
    bool has_four = has_complete_line(symbol, 4, four_directions);

    if (!has_three || !has_four) return false;

    for (const auto& three_direction : three_directions) {
        for (const auto& four_direction : four_directions) {
            if (three_direction != four_direction) return true;
        }
    }
    return false;
}

bool DiamondTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty() && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondTicTacToeBoard::clone() const {
    auto copy = std::make_unique<DiamondTicTacToeBoard>();
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 5; ++column) {
            copy->board[row][column] = board[row][column];
        }
    }
    copy->n_moves = n_moves;
    return copy;
}

std::vector<bgf::Move<char>>
DiamondTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 5; ++column) {
            if (is_valid_cell(row, column) && board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }
    return moves;
}

DiamondTicTacToeMinimaxPlayer::DiamondTicTacToeMinimaxPlayer(
    std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondTicTacToeMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int DiamondTicTacToeMinimaxPlayer::evaluate(
    const bgf::Board<char>& sim_board) const {
    constexpr int line_weights[2][5] = {
        {0, 2, 14, 0, 0},
        {0, 1, 5, 24, 0}
    };
    const auto& matrix = sim_board.get_board_matrix();
    int scores[2] = {0, 0};
    const char symbols[2] = {symbol, opponent_symbol()};

    for (int direction_index = 0; direction_index < 4; ++direction_index) {
        const auto& direction = DIRECTIONS[direction_index];
        for (int length = 3; length <= 4; ++length) {
            for (int row = 0; row < 5; ++row) {
                for (int column = 0; column < 5; ++column) {
                    int counts[2] = {0, 0};
                    bool valid_line = true;

                    for (int index = 0; index < length; ++index) {
                        int next_row = row + index * direction.first;
                        int next_column = column + index * direction.second;
                        if (next_row < 0 || next_row >= 5 ||
                            next_column < 0 || next_column >= 5 ||
                            matrix[next_row][next_column] == '#') {
                            valid_line = false;
                            break;
                        }

                        for (int side = 0; side < 2; ++side) {
                            if (matrix[next_row][next_column] == symbols[side]) {
                                ++counts[side];
                            }
                        }
                    }

                    if (!valid_line || (counts[0] != 0 && counts[1] != 0)) {
                        continue;
                    }

                    int line_index = length - 3;
                    for (int side = 0; side < 2; ++side) {
                        if (counts[side] > 0) {
                            scores[side] += line_weights[line_index][counts[side]];
                        }
                    }
                }
            }
        }
    }

    return scores[0] - scores[1];
}

int DiamondTicTacToeMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board, int depth, int alpha, int beta,
    bool maximizing) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe(
        "Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 + depth;
    if (sim_board.is_win(opponent_probe)) return -10000 - depth;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth == 0) return evaluate(sim_board);

    char mover = maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return 0;

    if (maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth - 1, alpha, beta, false);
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
        int score = minimax(sim_board, depth - 1, alpha, beta, true);
        sim_board.undo_move(move);
        best_score = std::min(best_score, score);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>> DiamondTicTacToeMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    std::stable_sort(moves.begin(), moves.end(),
        [](const bgf::Move<char>& left, const bgf::Move<char>& right) {
            int left_distance = std::abs(left.get_x() - 2) +
                                std::abs(left.get_y() - 2);
            int right_distance = std::abs(right.get_x() - 2) +
                                 std::abs(right.get_y() - 2);
            return left_distance < right_distance;
        });

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;
    int alpha = std::numeric_limits<int>::min();

    for (const auto& move : moves) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, SEARCH_DEPTH - 1, alpha,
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

DiamondTicTacToeConsoleUI::DiamondTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
DiamondTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<DiamondTicTacToeMinimaxPlayer>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
DiamondTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (valid diamond cells): ";

    while (!(std::cin >> row >> column) || row < 0 || row > 4 ||
           column < 0 || column > 4 ||
           std::abs(row - 2) + std::abs(column - 2) > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid diamond cell. Try again: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}
