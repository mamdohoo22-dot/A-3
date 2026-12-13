#include "FourByFour_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
    constexpr int DX[4] = { 0, 1, 1, 1 };
    constexpr int DY[4] = { 1, 0, 1, -1 };
}


FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    const char top[4] = { 'O', 'X', 'O', 'X' };
    const char bottom[4] = { 'X', 'O', 'X', 'O' };
    for (int j = 0; j < 4; ++j) {
        board[0][j] = top[j];
        board[3][j] = bottom[j];
    }
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int tx = move.get_x(), ty = move.get_y();
    int fx = *move.get_from_x(), fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(tx, ty) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != sym) return false;              
    if (board[tx][ty] != BLANK) return false;             
    if (std::abs(tx - fx) + std::abs(ty - fy) != 1) return false; 

    board[fx][fy] = BLANK;
    board[tx][ty] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int tx = move.get_x(), ty = move.get_y();
    int fx = *move.get_from_x(), fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(tx, ty) || !in_bounds(fx, fy)) return false;
    if (board[tx][ty] != sym || board[fx][fy] != BLANK) return false;

    board[tx][ty] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int d = 0; d < 4; ++d) {
                int ex = i + 2 * DX[d];
                int ey = j + 2 * DY[d];
                if (!in_bounds(ex, ey)) continue;

                if (board[i][j] == s &&
                    board[i + DX[d]][j + DY[d]] == s &&
                    board[ex][ey] == s) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    char next_symbol = player.get_symbol() == 'X' ? 'O' : 'X';
    return get_valid_moves(next_symbol).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    static constexpr int SX[4] = { -1, 1, 0, 0 };
    static constexpr int SY[4] = { 0, 0, -1, 1 };

    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;
            for (int k = 0; k < 4; ++k) {
                int nx = i + SX[k], ny = j + SY[k];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                    moves.emplace_back(nx, ny, symbol, i, j); 
                }
            }
        }
    }
    return moves;
}


FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}


int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    char me = this->symbol, opp = opponent_symbol();
    int score = 0;

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int d = 0; d < 4; ++d) {
                int ex = i + 2 * DX[d], ey = j + 2 * DY[d];
                if (!b.in_bounds(ex, ey)) continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char c = b.get_cell(i + k * DX[d], j + k * DY[d]);
                    if (c == me) ++mine;
                    else if (c == opp) ++theirs;
                }
                if (mine == 2 && theirs == 0) ++score;
                if (theirs == 2 && mine == 0) --score;
            }
        }
    }
    return score;
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
                                     int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe)) return depth - WIN_SCORE;

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return 0; 
    if (depth >= MAX_DEPTH) return evaluate(sim_board);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            sim_board.update_board(m);
            best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            sim_board.update_board(m);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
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
        int score = minimax(*sim_board, 1, std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_x from_y to_x to_y (0 to 3): ";

    while (!(std::cin >> fx >> fy >> tx >> ty) ||
        fx < 0 || fx > 3 || fy < 0 || fy > 3 || tx < 0 || tx > 3 || ty < 0 || ty > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
