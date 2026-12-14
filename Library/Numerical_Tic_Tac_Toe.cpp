#include "Numerical_Tic_Tac_Toe.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

namespace {
    constexpr int LINES[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };
}

NumericalTicTacToeBoard::NumericalTicTacToeBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool NumericalTicTacToeBoard::is_line_sum(char a, char b, char c) const {
    if (a == BLANK || b == BLANK || c == BLANK) return false;
    if (!std::isdigit(static_cast<unsigned char>(a)) ||
        !std::isdigit(static_cast<unsigned char>(b)) ||
        !std::isdigit(static_cast<unsigned char>(c))) return false;

    return (a - '0') + (b - '0') + (c - '0') == 15;
}

bool NumericalTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char number = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (!std::isdigit(static_cast<unsigned char>(number))) return false;

    int value = number - '0';
    if (value < 1 || value > 9 || used_numbers[value]) return false;

    board[x][y] = number;
    used_numbers[value] = true;
    ++n_moves;
    return true;
}

bool NumericalTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    char number = board[x][y];
    board[x][y] = BLANK;
    used_numbers[number - '0'] = false;
    --n_moves;
    return true;
}

bool NumericalTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (is_line_sum(board[i][0], board[i][1], board[i][2])) return true;
        if (is_line_sum(board[0][i], board[1][i], board[2][i])) return true;
    }

    return is_line_sum(board[0][0], board[1][1], board[2][2]) ||
           is_line_sum(board[0][2], board[1][1], board[2][0]);
}

bool NumericalTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> NumericalTicTacToeBoard::clone() const {
    auto copy = std::make_unique<NumericalTicTacToeBoard>();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            copy->board[i][j] = board[i][j];
        }
    }
    copy->n_moves = n_moves;
    for (int i = 0; i < 10; ++i) copy->used_numbers[i] = used_numbers[i];
    return copy;
}

std::vector<bgf::Move<char>> NumericalTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    bool odd_player = (symbol == 'X');

    for (int value = odd_player ? 1 : 2;
         value <= 9;
         value += 2) {
        if (used_numbers[value]) continue;

        for (int x = 0; x < 3; ++x) {
            for (int y = 0; y < 3; ++y) {
                if (board[x][y] == BLANK) {
                    moves.emplace_back(x, y, static_cast<char>('0' + value));
                }
            }
        }
    }
    return moves;
}

NumericalTicTacToeMinimaxPlayer::NumericalTicTacToeMinimaxPlayer(
    std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char NumericalTicTacToeMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int NumericalTicTacToeMinimaxPlayer::evaluate(
    const bgf::Board<char>& sim_board, char next_symbol) const {
    const auto& matrix = sim_board.get_board_matrix();
    bool used[10] = {};
    for (const auto& row : matrix) {
        for (char cell : row) {
            if (cell >= '1' && cell <= '9') {
                used[cell - '0'] = true;
            }
        }
    }

    int score = 0;
    char last_in_pair = next_symbol == 'X' ? 'O' : 'X';

    for (const auto& line : LINES) {
        int sum = 0;
        int empty_cells = 0;
        for (const auto& cell : line) {
            char value = matrix[cell[0]][cell[1]];
            if (value == ' ') {
                ++empty_cells;
            }
            else {
                sum += value - '0';
            }
        }

        if (empty_cells == 1) {
            int needed = 15 - sum;
            if (needed >= 1 && needed <= 9 && !used[needed]) {
                char completing_player = needed % 2 == 1 ? 'X' : 'O';
                int threat_value = completing_player == next_symbol ? 120 : 40;
                score += completing_player == symbol ? threat_value : -threat_value;
            }
        }
        else if (empty_cells == 2) {
            int ways = 0;
            for (int first = 1; first <= 9; ++first) {
                if (used[first]) continue;
                for (int second = first + 1; second <= 9; ++second) {
                    if (used[second] || first % 2 == second % 2) continue;
                    if (first + second == 15 - sum) ++ways;
                }
            }

            if (ways > 0) {
                score += (last_in_pair == symbol ? ways : -ways) * 4;
            }
        }
    }

    return score;
}

int NumericalTicTacToeMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board, char last_mover, int depth,
    int alpha, int beta, bool maximizing) const {
    bgf::Player<char> last_player(
        "Last player", last_mover, bgf::PlayerType::HUMAN);
    if (sim_board.is_win(last_player)) {
        return last_mover == symbol ? 10000 + depth : -10000 - depth;
    }
    if (sim_board.is_draw(last_player)) return 0;
    if (depth == 0) {
        return evaluate(sim_board, maximizing ? symbol : opponent_symbol());
    }

    char mover = maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return 0;

    if (maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, mover, depth - 1, alpha, beta, false);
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
        int score = minimax(sim_board, mover, depth - 1, alpha, beta, true);
        sim_board.undo_move(move);
        best_score = std::min(best_score, score);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>>
NumericalTicTacToeMinimaxPlayer::choose_move() {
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
        int score = minimax(*sim_board, symbol, SEARCH_DEPTH - 1, alpha,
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

NumericalTicTacToeConsoleUI::NumericalTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
NumericalTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol,
                                bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<NumericalTicTacToeMinimaxPlayer>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    std::cout << "Player 1 uses odd numbers (1, 3, 5, 7, 9).\n";
    std::cout << "Choose Player 1 type:\n1. Human\n2. Random Computer\n3. Smart AI\n> ";
    int type1 = 1;
    while (!(std::cin >> type1) || type1 < 1 || type1 > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1, 2, or 3: ";
    }

    std::cout << "Player 2 uses even numbers (2, 4, 6, 8).\n";
    std::cout << "Choose Player 2 type:\n1. Human\n2. Random Computer\n3. Smart AI\n> ";
    int type2 = 1;
    while (!(std::cin >> type2) || type2 < 1 || type2 > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1, 2, or 3: ";
    }

    auto to_player_type = [](int choice) {
        if (choice == 2) return bgf::PlayerType::RANDOM;
        if (choice == 3) return bgf::PlayerType::AI;
        return bgf::PlayerType::HUMAN;
    };

    return {
        create_player("Odd-Number Player", 'X', to_player_type(type1)),
        create_player("Even-Number Player", 'O', to_player_type(type2))
    };
}

std::optional<bgf::Move<char>>
NumericalTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = 0;
    int y = 0;
    int number = 0;
    bool odd_player = (player.get_symbol() == 'X');

    std::cout << "\n" << player.get_name() << " ("
              << (odd_player ? "odd numbers" : "even numbers")
              << "), enter row and column (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid position. Enter two numbers from 0 to 2: ";
    }

    std::cout << "Enter an "
              << (odd_player ? "odd number (1, 3, 5, 7, 9)" : "even number (2, 4, 6, 8)")
              << ": ";
    while (!(std::cin >> number) ||
           number < 1 || number > 9 ||
           ((number % 2 == 1) != odd_player)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid number for this player. Try again: ";
    }

    return bgf::Move<char>(x, y, static_cast<char>('0' + number));
}
