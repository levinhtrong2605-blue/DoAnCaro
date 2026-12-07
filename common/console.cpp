#include "console.hpp"

#include <chrono>
#include <iostream>
#include <thread>

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <conio.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace caro::console {

namespace {
int g_offsetX = 0;
int g_offsetY = 0;
} // namespace

bool GetWindowSize(int& cols, int& rows) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (hOut == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(hOut, &csbi)) {
        return false;
    }
    cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    return cols > 0 && rows > 0;
#else
    winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) != 0 || ws.ws_col == 0 || ws.ws_row == 0) {
        return false;
    }
    cols = ws.ws_col;
    rows = ws.ws_row;
    return true;
#endif
}

bool UpdateLayoutOffset() {
    int cols = LAYOUT_WIDTH;
    int rows = LAYOUT_HEIGHT;
    if (!GetWindowSize(cols, rows)) {
        cols = LAYOUT_WIDTH;
        rows = LAYOUT_HEIGHT;
    }
    const int newX = cols > LAYOUT_WIDTH ? (cols - LAYOUT_WIDTH) / 2 : 0;
    const int newY = rows > LAYOUT_HEIGHT ? (rows - LAYOUT_HEIGHT) / 2 : 0;
    const bool changed = (newX != g_offsetX) || (newY != g_offsetY);
    g_offsetX = newX;
    g_offsetY = newY;
    return changed;
}

void GotoXY(int x, int y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    x += g_offsetX;
    y += g_offsetY;
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        COORD pos{static_cast<SHORT>(x), static_cast<SHORT>(y)};
        SetConsoleCursorPosition(hOut, pos);
    }
#else
    std::cout << "\033[" << (y + 1) << ";" << (x + 1) << "H" << std::flush;
#endif
}

void SetColor(int fg, int bg) {
    fg &= 0x0F;
    bg &= 0x0F;
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        const WORD attr = static_cast<WORD>(fg | (bg << 4));
        SetConsoleTextAttribute(hOut, attr);
    }
#else
    constexpr int ANSI_FG[16] = {
        30, 34, 32, 36, 31, 35, 33, 37,
        90, 94, 92, 96, 91, 95, 93, 97
    };
    constexpr int ANSI_BG[16] = {
        40,  44,  42,  46,  41,  45,  43,  47,
        100, 104, 102, 106, 101, 105, 103, 107
    };
    std::cout << "\033[" << ANSI_FG[fg] << ";" << ANSI_BG[bg] << "m" << std::flush;
#endif
}

void SetColor(Color fg, Color bg) {
    SetColor(static_cast<int>(fg), static_cast<int>(bg));
}

void ResetColor() {
#ifdef _WIN32
    SetColor(Color::White, Color::Black);
#else
    std::cout << "\033[0m" << std::flush;
#endif
}

void ClearScreen() {
    // Mỗi lần vẽ lại toàn màn hình thì cập nhật độ lệch căn giữa theo kích thước cửa sổ mới nhất
    UpdateLayoutOffset();
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) {
        return;
    }
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(hOut, &csbi)) {
        return;
    }
    const DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
    DWORD written = 0;
    const COORD home{0, 0};
    FillConsoleOutputCharacterA(hOut, ' ', cellCount, home, &written);
    FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, home, &written);
    SetConsoleCursorPosition(hOut, home);
#else
    std::cout << "\033[0m\033[2J\033[H" << std::flush;
#endif
}

void HideCursor() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_CURSOR_INFO cursorInfo{};
        if (GetConsoleCursorInfo(hOut, &cursorInfo)) {
            cursorInfo.bVisible = FALSE;
            SetConsoleCursorInfo(hOut, &cursorInfo);
        }
    }
#else
    std::cout << "\033[?25l" << std::flush;
#endif
}

void ShowCursor() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_CURSOR_INFO cursorInfo{};
        if (GetConsoleCursorInfo(hOut, &cursorInfo)) {
            cursorInfo.bVisible = TRUE;
            SetConsoleCursorInfo(hOut, &cursorInfo);
        }
    }
#else
    std::cout << "\033[?25h" << std::flush;
#endif
}

void FixConsoleWindow(int widthCols, int heightRows) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        SMALL_RECT minRect{0, 0, 1, 1};
        SetConsoleWindowInfo(hOut, TRUE, &minRect);

        COORD bufferSize{static_cast<SHORT>(widthCols), static_cast<SHORT>(heightRows)};
        SetConsoleScreenBufferSize(hOut, bufferSize);

        SMALL_RECT winRect{0, 0, static_cast<SHORT>(widthCols - 1), static_cast<SHORT>(heightRows - 1)};
        SetConsoleWindowInfo(hOut, TRUE, &winRect);
    }

    HWND consoleWnd = GetConsoleWindow();
    if (consoleWnd != nullptr) {
        LONG style = GetWindowLong(consoleWnd, GWL_STYLE);
        style &= ~(WS_MAXIMIZEBOX | WS_SIZEBOX);
        SetWindowLong(consoleWnd, GWL_STYLE, style);
    }
#else
    if (isatty(STDOUT_FILENO)) {
        std::cout << "\033[8;" << heightRows << ";" << widthCols << "t" << std::flush;
    }
#endif
}

#ifndef _WIN32
namespace {

bool waitInputReady(int timeoutMs) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    return select(STDIN_FILENO + 1, &set, nullptr, nullptr, &tv) > 0;
}

int decodeByteOrEscape(unsigned char ch) {
    if (ch == '\r' || ch == '\n') {
        return KEY_ENTER;
    }
    if (ch == 127 || ch == 8) {
        return KEY_BACKSPACE;
    }
    if (ch == 27) {
        if (waitInputReady(25)) {
            unsigned char seq1 = 0;
            if (read(STDIN_FILENO, &seq1, 1) == 1) {
                if ((seq1 == '[' || seq1 == 'O') && waitInputReady(25)) {
                    unsigned char seq2 = 0;
                    if (read(STDIN_FILENO, &seq2, 1) == 1) {
                        switch (seq2) {
                            case 'A': return KEY_UP;
                            case 'B': return KEY_DOWN;
                            case 'C': return KEY_RIGHT;
                            case 'D': return KEY_LEFT;
                            default:  break;
                        }
                    }
                }
            }
        }
        return KEY_ESC;
    }
    return static_cast<int>(ch);
}

} // namespace
#endif

int ReadKey() {
#ifdef _WIN32
    const int ch = _getch();
    if (ch == EOF) {
        return KEY_EOF;
    }
    if (ch == 0 || ch == 224) {
        const int ext = _getch();
        switch (ext) {
            case 72: return KEY_UP;
            case 80: return KEY_DOWN;
            case 75: return KEY_LEFT;
            case 77: return KEY_RIGHT;
            default: return KEY_NONE;
        }
    }
    if (ch == '\r' || ch == '\n') {
        return KEY_ENTER;
    }
    if (ch == 27) {
        return KEY_ESC;
    }
    if (ch == 8) {
        return KEY_BACKSPACE;
    }
    return ch;
#else
    if (!isatty(STDIN_FILENO)) {
        unsigned char ch = 0;
        const ssize_t n = read(STDIN_FILENO, &ch, 1);
        if (n <= 0) {
            return KEY_EOF;
        }
        return decodeByteOrEscape(ch);
    }

    termios oldt{};
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {
        return KEY_EOF;
    }
    termios newt = oldt;
    newt.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    newt.c_cc[VMIN] = 1;
    newt.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    unsigned char ch = 0;
    const ssize_t n = read(STDIN_FILENO, &ch, 1);
    const int result = (n == 1) ? decodeByteOrEscape(ch) : KEY_EOF;

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
#endif
}

int PollKey() {
#ifdef _WIN32
    if (_kbhit()) {
        return ReadKey();
    }
    return KEY_NONE;
#else
    if (!isatty(STDIN_FILENO)) {
        return KEY_NONE;
    }
    termios oldt{};
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {
        return KEY_NONE;
    }
    termios newt = oldt;
    newt.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    newt.c_cc[VMIN] = 0;
    newt.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int result = KEY_NONE;
    if (waitInputReady(0)) {
        unsigned char ch = 0;
        if (read(STDIN_FILENO, &ch, 1) == 1) {
            result = decodeByteOrEscape(ch);
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
#endif
}

int ReadKeyWithResize(const std::function<void()>& onResize) {
    constexpr int POLL_MS = 50;
#ifdef _WIN32
    while (true) {
        if (_kbhit()) {
            return ReadKey();
        }
        if (UpdateLayoutOffset() && onResize) {
            onResize();
        }
        ::Sleep(POLL_MS);
    }
#else
    if (!isatty(STDIN_FILENO)) {
        return ReadKey();
    }
    termios oldt{};
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {
        return ReadKey();
    }
    termios newt = oldt;
    newt.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    newt.c_cc[VMIN] = 1;
    newt.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int result = KEY_EOF;
    while (true) {
        if (waitInputReady(POLL_MS)) {
            unsigned char ch = 0;
            if (read(STDIN_FILENO, &ch, 1) == 1) {
                result = decodeByteOrEscape(ch);
            }
            break;
        }
        if (UpdateLayoutOffset() && onResize) {
            onResize();
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
#endif
}

void SleepMs(int ms) {
    if (ms <= 0) {
        return;
    }
#ifdef _WIN32
    ::Sleep(static_cast<DWORD>(ms));
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
#endif
}

void Beep(int freqHz, int durationMs, bool enabled) {
    if (!enabled) {
        return;
    }
#ifdef _WIN32
    if (freqHz > 37 && durationMs > 0) {
        ::Beep(static_cast<DWORD>(freqHz), static_cast<DWORD>(durationMs));
    }
#else
    (void)freqHz;
    (void)durationMs;
    if (isatty(STDOUT_FILENO)) {
        std::cout << '\a' << std::flush;
    }
#endif
}

std::string ReadLine(const std::string& prompt) {
    if (!prompt.empty()) {
        std::cout << prompt << std::flush;
    }
    ShowCursor();

    std::string line;
#ifdef _WIN32
    if (!std::getline(std::cin, line)) {
        std::cin.clear();
        line.clear();
    }
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
        line.pop_back();
    }
#else
    if (!isatty(STDIN_FILENO)) {
        char ch = 0;
        while (read(STDIN_FILENO, &ch, 1) == 1) {
            if (ch == '\n') {
                break;
            }
            if (ch != '\r') {
                line.push_back(ch);
            }
        }
    } else {
        termios oldt{};
        const bool hasTerm = (tcgetattr(STDIN_FILENO, &oldt) == 0);
        if (hasTerm) {
            termios cooked = oldt;
            cooked.c_lflag |= static_cast<tcflag_t>(ICANON | ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &cooked);
        }

        char ch = 0;
        while (read(STDIN_FILENO, &ch, 1) == 1) {
            if (ch == '\n' || ch == '\r') {
                break;
            }
            line.push_back(ch);
        }

        if (hasTerm) {
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        }
    }
#endif

    HideCursor();
    return line;
}

} // namespace caro::console
