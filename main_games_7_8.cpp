#include <iostream>
#include <limits>
#include <memory>
#include "BoardGame_Framework.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"

int main() {
    std::cout << "1. 4x4 Tic-Tac-Toe\n2. Pyramid Tic-Tac-Toe\n> ";
    int choice;
    while (!(std::cin >> choice) || choice < 1 || choice > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }

    if (choice == 1) {
        auto ui = std::make_shared<FourByFourConsoleUI>();
        auto board = std::make_shared<FourByFourBoard>();
        bgf::GameEngine<char> game(board, ui->setup_players(), ui);
        game.run();
    }
    else {
        auto ui = std::make_shared<PyramidConsoleUI>();
        auto board = std::make_shared<PyramidBoard>();
        bgf::GameEngine<char> game(board, ui->setup_players(), ui);
        game.run();
    }
    return 0;
}
