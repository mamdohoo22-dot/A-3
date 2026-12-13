#define NOMINMAX
#include <windows.h>

#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "SUS_GAME.h"

namespace {

constexpr int ID_VS_AI = 1;
constexpr int ID_TWO_PLAYERS = 2;
constexpr int ID_RESTART = 3;
constexpr int ID_FIRST_CELL = 100;

constexpr int BOARD_SIZE = 3;
constexpr int CELL_SIZE = 100;
constexpr int CELL_GAP = 8;

HWND g_cells[BOARD_SIZE][BOARD_SIZE] = {};
HWND g_statusText = nullptr;
HWND g_scoreText = nullptr;
HFONT g_titleFont = nullptr;
HFONT g_buttonFont = nullptr;
HFONT g_cellFont = nullptr;

std::unique_ptr<bgf::GameEngine<char>> g_game;
bool g_vsAI = true;
bool g_gameOverMessageShown = false;

void SetControlFont(HWND control, HFONT font) {
    if (control && font) {
        SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
}

void UpdateScreen(HWND hwnd) {
    if (!g_game) {
        return;
    }

    const auto matrix = g_game->get_board().get_display_matrix();
    const bool gameOver = g_game->get_status() != bgf::GameStatus::IN_PROGRESS;

    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            const char cellText[2] = { matrix[row][col], '\0' };
            SetWindowTextA(g_cells[row][col], matrix[row][col] == ' ' ? " " : cellText);
            EnableWindow(g_cells[row][col], !gameOver);
        }
    }

    const auto& susBoard = static_cast<const SUSBoard&>(g_game->get_board());
    const std::string score =
        "S score: " + std::to_string(susBoard.get_score_s()) +
        "                   U score: " + std::to_string(susBoard.get_score_u());
    SetWindowTextA(g_scoreText, score.c_str());

    if (gameOver) {
        const std::string message = g_game->get_status_message();
        SetWindowTextA(g_statusText, message.c_str());

        if (!g_gameOverMessageShown) {
            g_gameOverMessageShown = true;
            MessageBoxA(hwnd, message.c_str(), "SUS - Game Over", MB_OK | MB_ICONINFORMATION);
        }
    }
    else {
        const auto& player = g_game->get_current_player();
        const std::string turn =
            "Turn: " + player.get_name() + " (" + player.get_symbol() + ")";
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

void StartGame(HWND hwnd, bool vsAI) {
    g_vsAI = vsAI;
    g_gameOverMessageShown = false;

    auto board = std::make_shared<SUSBoard>();
    auto playerS = std::make_shared<bgf::Player<char>>(
        "Player S", 'S', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> playerU;
    if (g_vsAI) {
        playerU = std::make_shared<SUSMinimaxPlayer>("Smart AI (U)", 'U');
    }
    else {
        playerU = std::make_shared<bgf::Player<char>>(
            "Player U", 'U', bgf::PlayerType::HUMAN);
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
        playerS, playerU
    };

    // The GUI handles drawing and input, so the GameEngine does not need a ConsoleUI.
    g_game = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
    UpdateScreen(hwnd);
}

void HandleCellClick(HWND hwnd, int controlId) {
    if (!g_game || g_game->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return;
    }

    const int index = controlId - ID_FIRST_CELL;
    const int row = index / BOARD_SIZE;
    const int col = index % BOARD_SIZE;
    const char symbol = g_game->get_current_player().get_symbol();

    const bgf::Move<char> move(row, col, symbol);
    if (!g_game->submit_move(move)) {
        MessageBeep(MB_ICONWARNING);
        return;
    }

    // If the next player is an AI/Random player, let GameEngine make its move.
    if (g_game->get_status() == bgf::GameStatus::IN_PROGRESS &&
        g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
        g_game->step_ai();
    }

    UpdateScreen(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        g_titleFont = CreateFontA(
            25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_buttonFont = CreateFontA(
            15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_cellFont = CreateFontA(
            48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND title = CreateWindowA(
            "STATIC", "SUS", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 8, 390, 35, hwnd, nullptr, nullptr, nullptr);
        SetControlFont(title, g_titleFont);

        HWND vsAIButton = CreateWindowA(
            "BUTTON", "Human vs Smart AI", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            20, 50, 185, 36, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_VS_AI)), nullptr, nullptr);
        SetControlFont(vsAIButton, g_buttonFont);

        HWND twoPlayersButton = CreateWindowA(
            "BUTTON", "Two Human Players", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            215, 50, 195, 36, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TWO_PLAYERS)), nullptr, nullptr);
        SetControlFont(twoPlayersButton, g_buttonFont);

        HWND restartButton = CreateWindowA(
            "BUTTON", "Restart", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            145, 94, 140, 32, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESTART)), nullptr, nullptr);
        SetControlFont(restartButton, g_buttonFont);

        g_statusText = CreateWindowA(
            "STATIC", "Turn: Player S (S)", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 137, 390, 28, hwnd, nullptr, nullptr, nullptr);
        SetControlFont(g_statusText, g_buttonFont);

        g_scoreText = CreateWindowA(
            "STATIC", "S score: 0                   U score: 0",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 166, 390, 28, hwnd, nullptr, nullptr, nullptr);
        SetControlFont(g_scoreText, g_buttonFont);

        const int boardLeft = 50;
        const int boardTop = 205;

        for (int row = 0; row < BOARD_SIZE; ++row) {
            for (int col = 0; col < BOARD_SIZE; ++col) {
                const int id = ID_FIRST_CELL + row * BOARD_SIZE + col;
                g_cells[row][col] = CreateWindowA(
                    "BUTTON", " ", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON | WS_TABSTOP,
                    boardLeft + col * (CELL_SIZE + CELL_GAP),
                    boardTop + row * (CELL_SIZE + CELL_GAP),
                    CELL_SIZE, CELL_SIZE,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    nullptr, nullptr);
                SetControlFont(g_cells[row][col], g_cellFont);
            }
        }

        StartGame(hwnd, true);
        return 0;
    }

    case WM_COMMAND: {
        const int controlId = LOWORD(wParam);

        if (controlId == ID_VS_AI) {
            StartGame(hwnd, true);
        }
        else if (controlId == ID_TWO_PLAYERS) {
            StartGame(hwnd, false);
        }
        else if (controlId == ID_RESTART) {
            StartGame(hwnd, g_vsAI);
        }
        else if (controlId >= ID_FIRST_CELL &&
                 controlId < ID_FIRST_CELL + BOARD_SIZE * BOARD_SIZE) {
            HandleCellClick(hwnd, controlId);
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_titleFont) DeleteObject(g_titleFont);
        if (g_buttonFont) DeleteObject(g_buttonFont);
        if (g_cellFont) DeleteObject(g_cellFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    const char CLASS_NAME[] = "FCAI_SUS_GUI_Window";

    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = CLASS_NAME;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassA(&windowClass)) {
        MessageBoxA(nullptr, "Could not register the window class.",
                    "SUS GUI", MB_OK | MB_ICONERROR);
        return 1;
    }

    HWND hwnd = CreateWindowA(
        CLASS_NAME,
        "FCAI Board Games - SUS",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        440, 575,
        nullptr, nullptr, instance, nullptr);

    if (!hwnd) {
        MessageBoxA(nullptr, "Could not create the game window.",
                    "SUS GUI", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG message = {};
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    return static_cast<int>(message.wParam);
}
