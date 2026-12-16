// ============================================================================
//  Games_GUI.cpp  -  ONE Windows (Win32) GUI for the whole FCAI board-game app
//
//  * Uses ONLY the existing classes (Board / Player / GameEngine ...).
//    Nothing in BoardGame_Framework.h is modified (Open/Closed Principle).
//  * GUI mode of the engine:  submit_move()  +  step_ai()
//  * Every game is described by a small "GameDef" record (data-driven), so the
//    same window code can draw and play any game (polymorphism + OCP).
//
//  Project setup (Visual Studio):  "Windows Desktop Application"
//     - add all game .h/.cpp files + Games_GUI.cpp
//     - EXCLUDE from build: main.cpp, XO_Windows.cpp, SUS_Windows.cpp
//       (each of them has its own entry point)
//     - dic.txt must be in the working directory (needed by Word Tic-Tac-Toe)
// ============================================================================

#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_GAME.h"
#include "FourinRow.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Misère_Tic_Tac_Toe.h"
#include "Diamond_Tic_Tac_Toe.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Tic_Tac_Toe.h"
#include "Infinity Tic-Tac-Toe.h"
#include "Memory Tic-Tac-Toe.h"

namespace {

// ----------------------------------------------------------------------------
//  How a human gives a move in each game
// ----------------------------------------------------------------------------
enum class InputMode {
    CELL,    // click a cell                       -> Move(r, c, symbol)
    COLUMN,  // click any cell of a column         -> Move(0, c, symbol)      (Four-in-a-row)
    SLIDE,   // click own piece, then target cell  -> Move(r, c, sym, fr, fc) (4x4)
    NUMBER,  // pick a number, then click a cell   -> Move(r, c, '1'..'9')    (Numerical)
    LETTER   // pick a letter, then click a cell   -> Move(r, c, 'A'..'Z')    (Word)
};

// ----------------------------------------------------------------------------
//  Everything the GUI needs to know about one game
// ----------------------------------------------------------------------------
struct GameDef {
    std::string title;
    std::string rules;
    InputMode   mode;
    char        sym1, sym2;          // symbols of player 1 / player 2
    std::string name1, name2;        // default player names
    char        invalid;             // display char of cells that must be hidden (0 = none)
    std::function<std::shared_ptr<bgf::Board<char>>()> makeBoard;
    // Smart AI factory. Empty function = this game has no smart AI.
    std::function<std::shared_ptr<bgf::Player<char>>(const std::string&, char)> makeAI;
    // Optional extra text (scores...) shown under the status line.
    std::function<std::string(const bgf::Board<char>&)> info;
};

std::vector<GameDef> BuildGames() {
    std::vector<GameDef> g;

    g.push_back({ "XO (3x3)",
        "Get three of your marks in a row, column or diagonal.",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<XOBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<XOMinimaxPlayer>(n, s); },
        nullptr });

    g.push_back({ "SUS (3x3)",
        "Player S only places S, player U only places U. Every S-U-S line you "
        "complete scores a point. When the board is full, most points wins.",
        InputMode::CELL, 'S', 'U', "Player S", "Player U", 0,
        [] { return std::make_shared<SUSBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<SUSMinimaxPlayer>(n, s); },
        [](const bgf::Board<char>& b) -> std::string {
            if (auto* sus = dynamic_cast<const SUSBoard*>(&b))
                return "S score: " + std::to_string(sus->get_score_s()) +
                       "     U score: " + std::to_string(sus->get_score_u());
            return "";
        } });

    g.push_back({ "Four-in-a-row (6x7)",
        "Click a column: your piece falls to the lowest free cell. "
        "First to connect four (any direction) wins.",
        InputMode::COLUMN, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<FourinRowBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<FourinRowMinimaxPlayer>(n, s); },
        nullptr });

    g.push_back({ "5x5 Tic-Tac-Toe",
        "Play until one cell is left (24 moves). The player with more "
        "three-in-a-row sequences wins.",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<FiveByFiveBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<FiveByFiveMinimaxPlayer>(n, s); },
        [](const bgf::Board<char>& b) -> std::string {
            if (auto* f = dynamic_cast<const FiveByFiveBoard*>(&b))
                return "X sequences: " + std::to_string(f->count_sequences('X')) +
                       "     O sequences: " + std::to_string(f->count_sequences('O'));
            return "";
        } });

    g.push_back({ "Word Tic-Tac-Toe",
        "Choose a letter from the list, then click a cell. The first player who "
        "forms a valid 3-letter word (any line) wins. Needs dic.txt.",
        InputMode::LETTER, 'X', 'O', "Player 1", "Player 2", 0,
        [] { return std::make_shared<WordBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<WordSmartPlayer>(n, s); },
        nullptr });

    g.push_back({ "Misere Tic-Tac-Toe",
        "Avoid making three in a row of YOUR OWN marks. Whoever completes a line loses.",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<Misère_Tic_Tac_Toe>(); },
        [](const std::string& n, char s) { return std::make_shared<Misère_Tic_Tac_Toe_MinimaxPlayer>(n, s); },
        nullptr });

    g.push_back({ "Diamond Tic-Tac-Toe",
        "Win by completing a line of 3 AND a line of 4 in different directions "
        "(they may share one mark).",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", '#',
        [] { return std::make_shared<DiamondTicTacToeBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<DiamondTicTacToeMinimaxPlayer>(n, s); },
        nullptr });

    g.push_back({ "4x4 Tic-Tac-Toe",
        "Click one of your pieces, then an adjacent empty cell (no diagonals, no "
        "jumps). First to align three pieces wins.",
        InputMode::SLIDE, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<FourByFourBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<FourByFourMinimaxPlayer>(n, s); },
        nullptr });

    g.push_back({ "Pyramid Tic-Tac-Toe",
        "Place your mark in an empty square of the pyramid. First to align three wins.",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", '#',
        [] { return std::make_shared<PyramidBoard>(); },
        [](const std::string& n, char s) { return std::make_shared<PyramidMinimaxPlayer>(n, s); },
        nullptr });

    g.push_back({ "Numerical Tic-Tac-Toe",
        "Player 1 uses odd numbers, player 2 even numbers (each number once). Pick "
        "a number, then click a cell. A line that sums to 15 wins.",
        InputMode::NUMBER, 'X', 'O', "Player 1 (odd)", "Player 2 (even)", 0,
        [] { return std::make_shared<NumericalTicTacToeBoard>(); },
        nullptr,
        nullptr });

    g.push_back({ "Infinity Tic-Tac-Toe",
        "After 6 marks are on the board, the oldest mark vanishes every turn. "
        "First to align three wins.",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<InfinityBoard>(); },
        nullptr,
        nullptr });

    g.push_back({ "Memory Tic-Tac-Toe",
        "Every mark is hidden right after it is placed - remember where everything "
        "is! First to align three wins.",
        InputMode::CELL, 'X', 'O', "Player X", "Player O", 0,
        [] { return std::make_shared<MemoryTicTacToeBoard>(); },
        nullptr,
        nullptr });

    return g;
}

// ----------------------------------------------------------------------------
//  Control IDs / constants
// ----------------------------------------------------------------------------
constexpr int ID_GAME_COMBO = 10, ID_P1_COMBO = 11, ID_P2_COMBO = 12, ID_START = 13;
constexpr int ID_NAME1 = 14, ID_NAME2 = 15;
constexpr int ID_BACK = 20, ID_RESTART = 21, ID_LETTER = 22;
constexpr int ID_NUM_BASE = 300;     // 301..309  = number buttons
constexpr int ID_CELL_BASE = 1000;   // board cells
constexpr UINT_PTR ID_TIMER_AI = 1;
constexpr int CLIENT_W = 640;

// ----------------------------------------------------------------------------
//  Global GUI state
// ----------------------------------------------------------------------------
HWND  g_main = nullptr;
HFONT g_titleFont = nullptr, g_uiFont = nullptr, g_smallFont = nullptr, g_cellFont = nullptr;

std::vector<GameDef> g_games;
const GameDef* g_def = nullptr;

// menu selections (remembered when returning to the menu)
int g_menuGame = 0, g_menuT1 = 0, g_menuT2 = 0;
std::string g_menuName1, g_menuName2;

// menu controls
std::vector<HWND> g_menuCtl;
HWND g_gameCombo, g_p1Combo, g_p2Combo, g_name1Edit, g_name2Edit, g_lblP1, g_lblP2, g_rulesText;

// game-screen controls
std::vector<HWND> g_gameCtl;
std::vector<HWND> g_cells;
HWND g_status, g_info, g_letterCombo = nullptr;
std::array<HWND, 10> g_numBtn{};

std::unique_ptr<bgf::GameEngine<char>> g_engine;
std::vector<std::vector<char>> g_display;
int  g_rows = 0, g_cols = 0;
int  g_selR = -1, g_selC = -1;     // selected piece (SLIDE mode)
int  g_selNumber = 0;              // selected number (NUMBER mode)
bool g_overShown = false;

bgf::PlayerType g_t1 = bgf::PlayerType::HUMAN, g_t2 = bgf::PlayerType::RANDOM;
std::string g_n1, g_n2;

// ----------------------------------------------------------------------------
//  Theme: blue -> purple gradient background with faint decorative symbols.
//  The background is rendered ONCE into a bitmap (see BuildBackground) and every
//  label / button / cell copies the part behind it, so nothing flickers.
// ----------------------------------------------------------------------------
HBITMAP g_bgBmp = nullptr;
int g_bgW = 0, g_bgH = 0;

COLORREF Lerp(COLORREF a, COLORREF b, double t) {
    auto mix = [t](int x, int y) { return static_cast<int>(x + (y - x) * t); };
    return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)), mix(GetBValue(a), GetBValue(b)));
}

void BuildBackground(int w, int h) {
    if (g_bgBmp) DeleteObject(g_bgBmp);
    HDC wdc = GetDC(g_main);
    HDC mdc = CreateCompatibleDC(wdc);
    g_bgBmp = CreateCompatibleBitmap(wdc, w, h);
    g_bgW = w; g_bgH = h;
    HGDIOBJ oldBmp = SelectObject(mdc, g_bgBmp);

    const COLORREF top = RGB(25, 55, 165), bottom = RGB(140, 55, 190);   // change these two to re-theme
    for (int y = 0; y < h; ++y) {
        HBRUSH b = CreateSolidBrush(Lerp(top, bottom, h > 1 ? static_cast<double>(y) / (h - 1) : 0.0));
        RECT line = { 0, y, w, y + 1 };
        FillRect(mdc, &line, b);
        DeleteObject(b);
    }

    // faint decorative game symbols (fixed seed -> same picture every time)
    const char* syms[] = { "X", "O", "#", "+", "?", "S", "U", "*", "7", "A", "15", "XO" };
    const COLORREF tints[] = { RGB(255, 255, 255), RGB(120, 225, 255), RGB(255, 140, 215) };
    unsigned seed = 20261214u;
    auto rnd = [&seed]() { seed = seed * 1103515245u + 12345u; return static_cast<int>((seed >> 16) & 0x7fff); };
    SetBkMode(mdc, TRANSPARENT);
    for (int i = 0; i < 42; ++i) {
        const int x = rnd() % w, y = rnd() % h;
        const int size = 28 + rnd() % 60;
        const int angle = (rnd() % 70 - 35) * 10;                 // tenths of a degree
        const char* t = syms[rnd() % (sizeof(syms) / sizeof(syms[0]))];
        const COLORREF base = Lerp(top, bottom, static_cast<double>(y) / h);
        SetTextColor(mdc, Lerp(base, tints[rnd() % 3], 0.10 + (rnd() % 8) / 100.0));
        HFONT f = CreateFontA(size, 0, angle, angle, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                              DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        HGDIOBJ oldF = SelectObject(mdc, f);
        TextOutA(mdc, x, y, t, static_cast<int>(strlen(t)));
        SelectObject(mdc, oldF);
        DeleteObject(f);
    }

    SelectObject(mdc, oldBmp);
    DeleteDC(mdc);
    ReleaseDC(g_main, wdc);
}

// Copies the background that lies behind control `ctl` into its DC (for transparent look)
void PaintBgBehind(HDC dc, HWND ctl, int w, int h) {
    if (!g_bgBmp) return;
    RECT r; GetWindowRect(ctl, &r);
    POINT p = { r.left, r.top };
    ScreenToClient(g_main, &p);
    HDC m = CreateCompatibleDC(dc);
    HGDIOBJ old = SelectObject(m, g_bgBmp);
    BitBlt(dc, 0, 0, w, h, m, p.x, p.y, SRCCOPY);
    SelectObject(m, old);
    DeleteDC(m);
}

// ----------------------------------------------------------------------------
//  Small helpers
// ----------------------------------------------------------------------------
HWND Make(std::vector<HWND>& bag, const char* cls, const char* text, DWORD style,
          int x, int y, int w, int h, int id = 0, HFONT font = nullptr) {
    HWND c = CreateWindowA(cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, g_main,
                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                           GetModuleHandleA(nullptr), nullptr);
    SendMessageA(c, WM_SETFONT, reinterpret_cast<WPARAM>(font ? font : g_uiFont), TRUE);
    bag.push_back(c);
    return c;
}

void DestroyAll(std::vector<HWND>& bag) {
    for (HWND h : bag) DestroyWindow(h);
    bag.clear();
}

void ResizeClient(int w, int h) {
    RECT r = { 0, 0, w, h };
    AdjustWindowRect(&r, static_cast<DWORD>(GetWindowLongA(g_main, GWL_STYLE)), FALSE);
    SetWindowPos(g_main, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
                 SWP_NOMOVE | SWP_NOZORDER);
    BuildBackground(w, h);
    InvalidateRect(g_main, nullptr, TRUE);
}

void SetText(HWND h, const std::string& s) {
    SetWindowTextA(h, s.c_str());
    InvalidateRect(h, nullptr, FALSE);   // owner-drawn labels repaint their own background
}

// Transparent, owner-drawn label. Alignment (DT_LEFT/DT_CENTER/DT_RIGHT) and colour
// are stored in the control's user-data and read back in DrawLabel().
HWND Label(std::vector<HWND>& bag, const char* text, UINT align, COLORREF color,
           int x, int y, int w, int h, HFONT font = nullptr) {
    HWND c = Make(bag, "STATIC", text, SS_OWNERDRAW, x, y, w, h, 0, font);
    SetWindowLongPtrA(c, GWLP_USERDATA, static_cast<LONG_PTR>((static_cast<unsigned long long>(color) << 4) | align));
    return c;
}

COLORREF CharColor(char ch) {
    switch (ch) {
    case 'X': return RGB(230, 40, 120);    // hot pink
    case 'O': return RGB(0, 150, 230);     // cyan-blue
    case 'S': return RGB(0, 170, 130);     // teal
    case 'U': return RGB(245, 130, 20);    // orange
    case '?': return RGB(110, 90, 170);    // hidden (Memory)
    default: break;
    }
    if (ch >= '1' && ch <= '9') return ((ch - '0') % 2) ? RGB(230, 40, 120) : RGB(0, 150, 230);
    return RGB(50, 40, 90);
}

bool IsOver() {
    return g_engine && g_engine->get_status() != bgf::GameStatus::IN_PROGRESS;
}

bool IsHumanTurn() {
    return g_engine && !IsOver() &&
           g_engine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
}

// ----------------------------------------------------------------------------
//  Menu screen
// ----------------------------------------------------------------------------
void FillTypeCombo(HWND cb, bool hasAI, int sel) {
    SendMessageA(cb, CB_RESETCONTENT, 0, 0);
    SendMessageA(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Human"));
    SendMessageA(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Random Computer"));
    if (hasAI) SendMessageA(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Smart AI"));
    SendMessageA(cb, CB_SETCURSEL, std::min(sel, hasAI ? 2 : 1), 0);
}

// Called when the selected game changes in the menu
void OnGameChanged(bool resetTypes) {
    int idx = static_cast<int>(SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0));
    if (idx < 0) idx = 0;
    g_menuGame = idx;
    const GameDef& d = g_games[idx];
    const bool hasAI = static_cast<bool>(d.makeAI);

    if (resetTypes) {
        g_menuT1 = 0;                  // Human
        g_menuT2 = hasAI ? 2 : 1;      // Smart AI if it exists, else Random
        g_menuName1 = d.name1;
        g_menuName2 = d.name2;
        SetText(g_name1Edit, g_menuName1);
        SetText(g_name2Edit, g_menuName2);
    }
    FillTypeCombo(g_p1Combo, hasAI, g_menuT1);
    FillTypeCombo(g_p2Combo, hasAI, g_menuT2);
    SetText(g_lblP1, "Player 1  (" + std::string(1, d.sym1) + ")");
    SetText(g_lblP2, "Player 2  (" + std::string(1, d.sym2) + ")");
    SetText(g_rulesText, d.rules + (hasAI ? "" : "\r\n(This game has no Smart AI - use Human or Random.)"));
}

void ShowMenu() {
    KillTimer(g_main, ID_TIMER_AI);
    g_engine.reset();
    DestroyAll(g_gameCtl);
    g_cells.clear();
    DestroyAll(g_menuCtl);
    ResizeClient(CLIENT_W, 520);

    Label(g_menuCtl, "FCAI Board Games", DT_CENTER, RGB(255, 255, 255), 20, 18, CLIENT_W - 40, 44, g_titleFont);

    Label(g_menuCtl, "Game:", DT_LEFT, RGB(255, 255, 255), 60, 92, 100, 24);
    g_gameCombo = Make(g_menuCtl, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                       200, 88, 380, 300, ID_GAME_COMBO);
    for (const auto& d : g_games)
        SendMessageA(g_gameCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(d.title.c_str()));
    SendMessageA(g_gameCombo, CB_SETCURSEL, g_menuGame, 0);

    g_lblP1 = Label(g_menuCtl, "Player 1", DT_LEFT, RGB(255, 255, 255), 60, 146, 140, 24);
    g_name1Edit = Make(g_menuCtl, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 200, 142, 170, 26, ID_NAME1);
    g_p1Combo = Make(g_menuCtl, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 380, 142, 200, 200, ID_P1_COMBO);

    g_lblP2 = Label(g_menuCtl, "Player 2", DT_LEFT, RGB(255, 255, 255), 60, 196, 140, 24);
    g_name2Edit = Make(g_menuCtl, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 200, 192, 170, 26, ID_NAME2);
    g_p2Combo = Make(g_menuCtl, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 380, 192, 200, 200, ID_P2_COMBO);

    Label(g_menuCtl, "Rules:", DT_LEFT, RGB(255, 236, 140), 60, 250, 100, 22, g_smallFont);
    g_rulesText = Label(g_menuCtl, "", DT_LEFT, RGB(215, 225, 255), 60, 274, CLIENT_W - 120, 100, g_smallFont);

    Make(g_menuCtl, "BUTTON", "Start Game", BS_OWNERDRAW | WS_TABSTOP, 220, 410, 200, 46, ID_START);

    // fill the controls with the remembered values
    const GameDef& d = g_games[g_menuGame];
    SetText(g_name1Edit, g_menuName1.empty() ? d.name1 : g_menuName1);
    SetText(g_name2Edit, g_menuName2.empty() ? d.name2 : g_menuName2);
    OnGameChanged(false);
}

// ----------------------------------------------------------------------------
//  Game screen
// ----------------------------------------------------------------------------
std::shared_ptr<bgf::Player<char>> MakePlayer(bgf::PlayerType t, const std::string& name, char sym) {
    if (t == bgf::PlayerType::AI && g_def->makeAI) return g_def->makeAI(name, sym);
    if (t == bgf::PlayerType::HUMAN)
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    return std::make_shared<bgf::RandomPlayer<char>>(name, sym);   // Random (or AI fallback)
}

void RefreshNumberButtons() {
    if (g_def->mode != InputMode::NUMBER) return;
    bool used[10] = {};
    for (const auto& row : g_engine->get_board().get_board_matrix())
        for (char ch : row)
            if (ch >= '1' && ch <= '9') used[ch - '0'] = true;

    const bool human = IsHumanTurn();
    const bool odd = human && g_engine->get_current_player().get_symbol() == g_def->sym1;
    if (g_selNumber && (used[g_selNumber] || ((g_selNumber % 2 == 1) != odd))) g_selNumber = 0;

    for (int n = 1; n <= 9; ++n) {
        const bool mine = ((n % 2 == 1) == odd);
        EnableWindow(g_numBtn[n], human && mine && !used[n]);
        SetText(g_numBtn[n], g_selNumber == n ? "[" + std::to_string(n) + "]" : std::to_string(n));
    }
}

void UpdateScreen() {
    if (!g_engine) return;
    const bgf::Board<char>& board = g_engine->get_board();
    const bool over = IsOver();

    // Show the real board when the game ends (reveals Memory Tic-Tac-Toe)
    g_display = over ? board.get_board_matrix() : board.get_display_matrix();

    for (int r = 0; r < g_rows; ++r)
        for (int c = 0; c < g_cols; ++c) {
            HWND cell = g_cells[r * g_cols + c];
            if (g_def->invalid && g_display[r][c] == g_def->invalid)
                ShowWindow(cell, SW_HIDE);
            else {
                ShowWindow(cell, SW_SHOW);
                InvalidateRect(cell, nullptr, FALSE);
            }
        }

    if (over) {
        SetText(g_status, g_engine->get_status_message());
    } else {
        const bgf::Player<char>& p = g_engine->get_current_player();
        std::string who = p.get_name();
        if (g_def->mode == InputMode::NUMBER)
            who += (p.get_symbol() == g_def->sym1) ? " (odd numbers)" : " (even numbers)";
        else
            who += " (" + std::string(1, p.get_symbol()) + ")";
        SetText(g_status, p.get_type() == bgf::PlayerType::HUMAN ? "Turn: " + who
                                                                 : who + " is thinking...");
    }

    if (g_def->info) SetText(g_info, g_def->info(board));
    else SetText(g_info, "Moves played: " + std::to_string(board.get_n_moves()));

    RefreshNumberButtons();

    if (over && !g_overShown) {
        g_overShown = true;
        UpdateWindow(g_main);   // repaint the final board first
        MessageBoxA(g_main, g_engine->get_status_message().c_str(),
                    (g_def->title + " - Game Over").c_str(), MB_OK | MB_ICONINFORMATION);
    }
}

// If it is a computer player's turn, let the framework play it after a short delay
void ScheduleAI() {
    if (!g_engine || IsOver()) return;
    if (g_engine->get_current_player().get_type() != bgf::PlayerType::HUMAN)
        SetTimer(g_main, ID_TIMER_AI, 500, nullptr);
}

void BuildGameScreen() {
    const GameDef& d = *g_def;
    g_rows = g_engine->get_board().get_rows();
    g_cols = g_engine->get_board().get_columns();
    g_display = g_engine->get_board().get_display_matrix();

    const bool extras = (d.mode == InputMode::NUMBER || d.mode == InputMode::LETTER);
    const int gap = 6;
    const int cell = std::max(40, std::min({ 100, (600 - gap * (g_cols - 1)) / g_cols,
                                              (440 - gap * (g_rows - 1)) / g_rows }));
    const int boardW = g_cols * cell + (g_cols - 1) * gap;
    const int boardH = g_rows * cell + (g_rows - 1) * gap;
    const int left = (CLIENT_W - boardW) / 2;
    const int top = extras ? 160 : 118;

    if (g_cellFont) DeleteObject(g_cellFont);
    g_cellFont = CreateFontA(static_cast<int>(cell * 0.62), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    Label(g_gameCtl, d.title.c_str(), DT_CENTER, RGB(255, 255, 255), 20, 8, CLIENT_W - 40, 36, g_titleFont);
    g_status = Label(g_gameCtl, "", DT_CENTER, RGB(255, 236, 140), 20, 50, CLIENT_W - 40, 26);
    g_info = Label(g_gameCtl, "", DT_CENTER, RGB(215, 225, 255), 20, 80, CLIENT_W - 40, 24, g_smallFont);

    if (d.mode == InputMode::NUMBER) {
        for (int n = 1; n <= 9; ++n)
            g_numBtn[n] = Make(g_gameCtl, "BUTTON", std::to_string(n).c_str(), BS_OWNERDRAW | WS_TABSTOP,
                               104 + (n - 1) * 48, 114, 44, 36, ID_NUM_BASE + n);
    } else if (d.mode == InputMode::LETTER) {
        Label(g_gameCtl, "Letter:", DT_RIGHT, RGB(255, 255, 255), 190, 120, 80, 24);
        g_letterCombo = Make(g_gameCtl, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                             280, 116, 90, 300, ID_LETTER);
        for (char ch = 'A'; ch <= 'Z'; ++ch) {
            char s[2] = { ch, 0 };
            SendMessageA(g_letterCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s));
        }
        SendMessageA(g_letterCombo, CB_SETCURSEL, 0, 0);
    }

    g_cells.assign(g_rows * g_cols, nullptr);
    for (int r = 0; r < g_rows; ++r)
        for (int c = 0; c < g_cols; ++c) {
            const int id = ID_CELL_BASE + r * g_cols + c;
            g_cells[r * g_cols + c] =
                Make(g_gameCtl, "BUTTON", "", BS_OWNERDRAW | WS_TABSTOP,
                     left + c * (cell + gap), top + r * (cell + gap), cell, cell, id);
        }

    const int below = top + boardH + 14;
    Label(g_gameCtl, d.rules.c_str(), DT_CENTER, RGB(215, 225, 255), 40, below, CLIENT_W - 80, 44, g_smallFont);
    Make(g_gameCtl, "BUTTON", "Back to Menu", BS_OWNERDRAW | WS_TABSTOP, 150, below + 52, 160, 36, ID_BACK);
    Make(g_gameCtl, "BUTTON", "Restart", BS_OWNERDRAW | WS_TABSTOP, 330, below + 52, 160, 36, ID_RESTART);

    ResizeClient(CLIENT_W, below + 52 + 36 + 20);
}

void StartGame() {
    KillTimer(g_main, ID_TIMER_AI);
    DestroyAll(g_menuCtl);
    DestroyAll(g_gameCtl);
    g_cells.clear();
    g_selR = g_selC = -1;
    g_selNumber = 0;
    g_overShown = false;

    auto board = g_def->makeBoard();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
        MakePlayer(g_t1, g_n1, g_def->sym1),
        MakePlayer(g_t2, g_n2, g_def->sym2)
    };
    // The GUI draws everything itself, so the engine gets no ConsoleUI (nullptr)
    g_engine = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);

    BuildGameScreen();
    UpdateScreen();
    ScheduleAI();
}

void OnStartClicked() {
    g_menuGame = static_cast<int>(SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0));
    g_def = &g_games[g_menuGame];

    auto readTypes = [](HWND cb) {
        const int s = static_cast<int>(SendMessageA(cb, CB_GETCURSEL, 0, 0));
        return s == 2 ? bgf::PlayerType::AI : s == 1 ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
    };
    g_menuT1 = static_cast<int>(SendMessageA(g_p1Combo, CB_GETCURSEL, 0, 0));
    g_menuT2 = static_cast<int>(SendMessageA(g_p2Combo, CB_GETCURSEL, 0, 0));
    g_t1 = readTypes(g_p1Combo);
    g_t2 = readTypes(g_p2Combo);

    char buf[64];
    GetWindowTextA(g_name1Edit, buf, sizeof(buf));
    g_n1 = buf[0] ? buf : g_def->name1;
    GetWindowTextA(g_name2Edit, buf, sizeof(buf));
    g_n2 = buf[0] ? buf : g_def->name2;
    g_menuName1 = g_n1;
    g_menuName2 = g_n2;

    StartGame();
}

// ----------------------------------------------------------------------------
//  Human input
// ----------------------------------------------------------------------------
void OnCellClicked(int r, int c) {
    if (!IsHumanTurn()) return;

    const char sym = g_engine->get_current_player().get_symbol();
    std::optional<bgf::Move<char>> move;

    switch (g_def->mode) {
    case InputMode::CELL:
        move = bgf::Move<char>(r, c, sym);
        break;

    case InputMode::COLUMN:
        move = bgf::Move<char>(0, c, sym);   // the board drops it to the lowest free row
        break;

    case InputMode::SLIDE:
        if (g_selR < 0 || g_display[r][c] == sym) {          // choose / change piece
            if (g_display[r][c] == sym) { g_selR = r; g_selC = c; UpdateScreen(); }
            else MessageBeep(MB_ICONWARNING);
            return;
        }
        move = bgf::Move<char>(r, c, sym, g_selR, g_selC);   // target + origin
        break;

    case InputMode::NUMBER:
        if (!g_selNumber) { SetText(g_info, "Pick a number first!"); MessageBeep(MB_ICONWARNING); return; }
        move = bgf::Move<char>(r, c, static_cast<char>('0' + g_selNumber));
        break;

    case InputMode::LETTER: {
        const int i = static_cast<int>(SendMessageA(g_letterCombo, CB_GETCURSEL, 0, 0));
        move = bgf::Move<char>(r, c, static_cast<char>('A' + (i < 0 ? 0 : i)));
        break;
    }
    }

    if (!g_engine->submit_move(*move)) {      // the framework validates the move
        MessageBeep(MB_ICONWARNING);
        return;
    }
    g_selR = g_selC = -1;
    g_selNumber = 0;
    UpdateScreen();
    ScheduleAI();
}

// Transparent label: paint the background behind it, then the text
void DrawLabel(const DRAWITEMSTRUCT* d) {
    RECT rc = d->rcItem;
    const int w = rc.right, h = rc.bottom;
    PaintBgBehind(d->hDC, d->hwndItem, w, h);

    const unsigned long long u = static_cast<unsigned long long>(GetWindowLongPtrA(d->hwndItem, GWLP_USERDATA));
    const UINT align = static_cast<UINT>(u & 0xF);
    const COLORREF color = static_cast<COLORREF>(u >> 4);

    char buf[512];
    GetWindowTextA(d->hwndItem, buf, sizeof(buf));
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, color);
    HGDIOBJ old = SelectObject(d->hDC, reinterpret_cast<HFONT>(SendMessageA(d->hwndItem, WM_GETFONT, 0, 0)));
    const UINT flags = align | (h >= 40 ? DT_WORDBREAK : (DT_VCENTER | DT_SINGLELINE));
    DrawTextA(d->hDC, buf, -1, &rc, flags);
    SelectObject(d->hDC, old);
}

// Rounded purple push button (Start / Back / Restart / number buttons)
void DrawButton(const DRAWITEMSTRUCT* d) {
    HDC dc = d->hDC;
    RECT rc = d->rcItem;
    PaintBgBehind(dc, d->hwndItem, rc.right, rc.bottom);

    const bool disabled = (d->itemState & ODS_DISABLED) != 0;
    const bool pressed = (d->itemState & ODS_SELECTED) != 0;
    HBRUSH fill = CreateSolidBrush(disabled ? RGB(100, 90, 150) : pressed ? RGB(95, 60, 190) : RGB(150, 95, 240));
    HPEN pen = CreatePen(PS_SOLID, 2, disabled ? RGB(140, 130, 185) : RGB(215, 195, 255));
    HGDIOBJ oldB = SelectObject(dc, fill), oldP = SelectObject(dc, pen);
    RoundRect(dc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, 16, 16);
    SelectObject(dc, oldB); SelectObject(dc, oldP);
    DeleteObject(fill); DeleteObject(pen);

    char buf[64];
    GetWindowTextA(d->hwndItem, buf, sizeof(buf));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, disabled ? RGB(185, 178, 215) : RGB(255, 255, 255));
    HGDIOBJ old = SelectObject(dc, reinterpret_cast<HFONT>(SendMessageA(d->hwndItem, WM_GETFONT, 0, 0)));
    DrawTextA(dc, buf, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old);
}

// Owner-draw painting of one board cell
void DrawCell(const DRAWITEMSTRUCT* d) {
    const int idx = static_cast<int>(d->CtlID) - ID_CELL_BASE;
    const int r = idx / g_cols, c = idx % g_cols;
    if (r < 0 || r >= static_cast<int>(g_display.size()) || c >= g_cols) return;

    const char ch = g_display[r][c];
    HDC dc = d->hDC;
    RECT rc = d->rcItem;
    PaintBgBehind(dc, d->hwndItem, rc.right, rc.bottom);     // rounded corners show the gradient
    const bool pressed = (d->itemState & ODS_SELECTED) != 0;
    const int radius = std::max(10, static_cast<int>((rc.right - rc.left) / 4));

    auto roundBox = [&](COLORREF fillCol, COLORREF edgeCol) {
        HBRUSH b = CreateSolidBrush(fillCol);
        HPEN p = CreatePen(PS_SOLID, 2, edgeCol);
        HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
        RoundRect(dc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, radius, radius);
        SelectObject(dc, ob); SelectObject(dc, op);
        DeleteObject(b); DeleteObject(p);
    };

    if (g_def->mode == InputMode::COLUMN) {                   // Four-in-a-row look
        roundBox(RGB(60, 40, 150), RGB(150, 120, 235));
        COLORREF col = ch == 'X' ? RGB(240, 70, 140) : ch == 'O' ? RGB(60, 210, 240) : RGB(225, 220, 250);
        HBRUSH disc = CreateSolidBrush(col);
        HGDIOBJ oldB = SelectObject(dc, disc);
        HGDIOBJ oldP = SelectObject(dc, GetStockObject(NULL_PEN));
        Ellipse(dc, rc.left + 7, rc.top + 7, rc.right - 7, rc.bottom - 7);
        SelectObject(dc, oldB);
        SelectObject(dc, oldP);
        DeleteObject(disc);
        return;
    }

    COLORREF bgCol = (r == g_selR && c == g_selC) ? RGB(255, 226, 120)    // selected piece (4x4)
                   : pressed                       ? RGB(205, 195, 240)
                   : ch == ' '                     ? RGB(238, 232, 255)   // empty
                                                   : RGB(252, 250, 255);  // filled
    roundBox(bgCol, RGB(90, 60, 170));

    if (ch != ' ') {
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, CharColor(ch));
        HGDIOBJ old = SelectObject(dc, g_cellFont);
        char text[2] = { ch, 0 };
        DrawTextA(dc, text, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, old);
    }
}

// ----------------------------------------------------------------------------
//  Window procedure
// ----------------------------------------------------------------------------
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_main = hwnd;
        auto font = [](int h, int w) {
            return CreateFontA(h, 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        };
        g_titleFont = font(30, FW_BOLD);
        g_uiFont = font(18, FW_SEMIBOLD);
        g_smallFont = font(16, FW_NORMAL);
        g_games = BuildGames();
        g_menuT1 = 0;
        g_menuT2 = g_games[0].makeAI ? 2 : 1;
        ShowMenu();
        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wParam), code = HIWORD(wParam);
        if (id == ID_GAME_COMBO && code == CBN_SELCHANGE) OnGameChanged(true);
        else if (id == ID_START) OnStartClicked();
        else if (id == ID_BACK) ShowMenu();
        else if (id == ID_RESTART) StartGame();
        else if (id > ID_NUM_BASE && id <= ID_NUM_BASE + 9) {
            g_selNumber = id - ID_NUM_BASE;
            RefreshNumberButtons();
        }
        else if (id >= ID_CELL_BASE && code == BN_CLICKED && g_cols > 0)
            OnCellClicked((id - ID_CELL_BASE) / g_cols, (id - ID_CELL_BASE) % g_cols);
        return 0;
    }

    case WM_ERASEBKGND:
        if (g_bgBmp) {                       // gradient + symbols, pre-rendered
            HDC dc = reinterpret_cast<HDC>(wParam);
            HDC m = CreateCompatibleDC(dc);
            HGDIOBJ old = SelectObject(m, g_bgBmp);
            BitBlt(dc, 0, 0, g_bgW, g_bgH, m, 0, 0, SRCCOPY);
            SelectObject(m, old);
            DeleteDC(m);
            return 1;
        }
        break;

    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT* d = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (d->CtlType == ODT_STATIC) DrawLabel(d);
        else if (static_cast<int>(d->CtlID) >= ID_CELL_BASE) DrawCell(d);
        else DrawButton(d);
        return TRUE;
    }

    case WM_TIMER:
        if (wParam == ID_TIMER_AI) {
            KillTimer(hwnd, ID_TIMER_AI);
            if (g_engine && !IsOver() && !IsHumanTurn()) {
                if (g_engine->step_ai()) {          // the framework asks the AI/Random player
                    UpdateScreen();
                    ScheduleAI();                   // handles AI-vs-AI / Random-vs-Random
                } else {
                    SetText(g_status, "Computer player has no valid move.");
                }
            }
        }
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, ID_TIMER_AI);
        if (g_bgBmp) DeleteObject(g_bgBmp);
        for (HFONT f : { g_titleFont, g_uiFont, g_smallFont, g_cellFont })
            if (f) DeleteObject(f);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    const char CLASS_NAME[] = "FCAI_AllGames_GUI";

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = inst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(60, 40, 150));   // fallback only; WM_ERASEBKGND paints the gradient
    if (!RegisterClassA(&wc)) return 1;

    HWND hwnd = CreateWindowA(CLASS_NAME, "FCAI Board Games",
                              WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                              CW_USEDEFAULT, CW_USEDEFAULT, 660, 560,
                              nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageA(&m, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &m)) {      // gives TAB-key navigation between controls
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
    }
    return static_cast<int>(m.wParam);
}
