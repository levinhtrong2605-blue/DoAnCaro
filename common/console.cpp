#include "console.hpp"

#include <chrono>
#include <algorithm>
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
#include <sys/select.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace caro::console {

WindowSize GetWindowSize() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        return {info.srWindow.Right - info.srWindow.Left + 1,
                info.srWindow.Bottom - info.srWindow.Top + 1};
    }
#else
    winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row) {
        return {static_cast<int>(ws.ws_col), static_cast<int>(ws.ws_row)};
    }
#endif
    return {112, 34};
}

void GotoXY(int x, int y) {
    std::cout << std::flush;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(hOut, &info)) {
            const int width = info.srWindow.Right - info.srWindow.Left + 1;
            const int height = info.srWindow.Bottom - info.srWindow.Top + 1;
            if (x >= width) x = width - 1;
            if (y >= height) y = height - 1;
            COORD pos{static_cast<SHORT>(info.srWindow.Left + x),
                      static_cast<SHORT>(info.srWindow.Top + y)};
            SetConsoleCursorPosition(hOut, pos);
        }
    }
#else
    std::cout << "\033[" << (y + 1) << ";" << (x + 1) << "H" << std::flush;
#endif
}

void SetColor(int fg, int bg) {
    std::cout << std::flush;
    fg &= 0x0F;
    bg &= 0x0F;
    // Map the original dark canvas to a readable light palette.
    // Explicit colored highlights (cursor and winning cells) are preserved.
    if (bg == static_cast<int>(Color::Black)) {
        constexpr int lightForeground[16] = {0,1,2,3,4,5,6,0,8,1,2,3,4,5,6,0};
        fg = lightForeground[fg];
        bg = static_cast<int>(Color::BrightWhite);
    }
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
    SetColor(Color::Black, Color::BrightWhite);
}

void ClearScreen() {
    std::cout << std::flush;
    ResetColor();
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) {
        return;
    }
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(hOut, &csbi)) {
        return;
    }
    const DWORD width = static_cast<DWORD>(csbi.srWindow.Right - csbi.srWindow.Left + 1);
    DWORD written = 0;
    for (int y = csbi.srWindow.Top; y <= csbi.srWindow.Bottom; ++y) {
        const COORD row{csbi.srWindow.Left, static_cast<SHORT>(y)};
        FillConsoleOutputCharacterA(hOut, ' ', width, row, &written);
        FillConsoleOutputAttribute(hOut, csbi.wAttributes, width, row, &written);
    }
    SetConsoleCursorPosition(hOut, {csbi.srWindow.Left, csbi.srWindow.Top});
#else
    std::cout << "\033[2J\033[H" << std::flush;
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
    // Retain API compatibility, but never force terminal dimensions or disable resize.
    (void)widthCols;
    (void)heightRows;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void WriteAt(int x, int y, const std::string& text, Color fg, Color bg) {
    const auto size = GetWindowSize();
    // Reserve last column to avoid autowrap; never clamp an out-of-bounds draw.
    if (x < 0 || y < 0 || x >= size.cols - 1 || y >= size.rows) return;
    const auto limit = static_cast<std::size_t>(size.cols - 1 - x);
    std::string safe;
    for (std::size_t i = 0; i < text.size() && safe.size() < limit;) {
        const auto ch = static_cast<unsigned char>(text[i]);
        // UTF-8: keep complete sequences; byte length is a conservative width bound.
        const std::size_t n = ch < 128 ? 1 : (ch >= 0xC2 && ch <= 0xDF ? 2 :
            (ch >= 0xE0 && ch <= 0xEF ? 3 : (ch >= 0xF0 && ch <= 0xF4 ? 4 : 0)));
        if (!n || i + n > text.size()) { safe += '?'; ++i; continue; }
        bool valid = true;
        for (std::size_t j = 1; j < n; ++j)
            if ((static_cast<unsigned char>(text[i+j]) & 0xC0) != 0x80) valid = false;
        if (!valid) { safe += '?'; ++i; continue; }
        if (safe.size() + n > limit) break;
        if (ch < 32 || ch == 127) safe += ' ';
        else safe.append(text, i, n);
        i += n;
    }
    GotoXY(x, y);
    SetColor(fg, bg);
    std::cout << safe << std::flush;
    ResetColor();
}

bool SameSize(WindowSize a, WindowSize b) { return a.cols == b.cols && a.rows == b.rows; }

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
        return waitInputReady(0) ? ReadKey() : KEY_NONE;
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

std::string ReadLineResponsive(int row, const std::function<void(WindowSize)>& render) {
    // Retain the edited text when the viewport changes; the line is drawn
    // explicitly rather than relying on terminal echo at stale coordinates.
    std::string line;
    constexpr std::size_t maxBytes = 256;
    WindowSize previous{0,0};
    bool dirty = true;
    bool finished = false;
    auto eraseLast = [&] {
        if (line.empty()) return;
        std::size_t pos = line.size() - 1;
        while (pos > 0 && (static_cast<unsigned char>(line[pos]) & 0xC0) == 0x80) --pos;
        line.resize(pos);
        dirty = true;
    };
    auto append = [&](const std::string& bytes) {
        if (line.size() + bytes.size() <= maxBytes) { line += bytes; dirty = true; }
    };
#ifdef _WIN32
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (input == INVALID_HANDLE_VALUE || !GetConsoleMode(input, &mode)) {
        ClearScreen(); render(GetWindowSize()); GotoXY(1,row); return ReadLine("> ");
    }
    // Read Unicode keyboard events instead of using _getch's ambiguous byte
    // prefixes. Native console mode is not changed, so it needs no restoration.
    wchar_t highSurrogate = 0;
#else
    // Keep noncanonical input active for the entire edit session. Switching
    // back to cooked mode between polls would let the terminal consume an
    // erase character before our own text buffer sees it.
    struct LineTerminalMode {
        termios original{};
        bool active = false;
        LineTerminalMode() {
            if (!isatty(STDIN_FILENO) || tcgetattr(STDIN_FILENO,&original)!=0) return;
            termios raw=original;
            raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
            raw.c_cc[VMIN]=0;raw.c_cc[VTIME]=0;
            active=tcsetattr(STDIN_FILENO,TCSANOW,&raw)==0;
        }
        ~LineTerminalMode() { if(active) tcsetattr(STDIN_FILENO,TCSANOW,&original); }
    } terminalMode;
#endif
    HideCursor();
    while (!finished) {
        const auto size = GetWindowSize();
        const bool resized = !SameSize(size, previous);
        if (resized) {
            ClearScreen();
            if (size.cols >= 12 && size.rows > row) render(size);
            else WriteAt(0,0,"Phong to cua so de nhap.",Color::Red);
            previous = size;
        }
        if ((dirty || resized) && size.cols >= 12 && size.rows > row) {
            const auto available = static_cast<std::size_t>(size.cols - 5);
            std::size_t first = line.size() > available ? line.size() - available : 0;
            while (first < line.size() && (static_cast<unsigned char>(line[first]) & 0xC0) == 0x80) ++first;
            WriteAt(1,row,std::string(static_cast<std::size_t>(size.cols-2),' '));
            WriteAt(1,row,"> " + line.substr(first) + "_");
        }
        dirty = false;
#ifdef _WIN32
        INPUT_RECORD event{};
        DWORD count = 0;
        if (!PeekConsoleInputW(input,&event,1,&count)) break;
        if (!count) { SleepMs(25); continue; }
        if (!ReadConsoleInputW(input,&event,1,&count)) break;
        if (!count || event.EventType != KEY_EVENT || !event.Event.KeyEvent.bKeyDown) continue;
        const auto& key = event.Event.KeyEvent;
        if (key.wVirtualKeyCode == VK_RETURN) { finished = true; continue; }
        if (key.wVirtualKeyCode == VK_ESCAPE) { line.clear(); finished = true; continue; }
        if (key.wVirtualKeyCode == VK_BACK) {
            highSurrogate = 0;
            for (unsigned i=0; i<key.wRepeatCount; ++i) eraseLast();
            continue;
        }
        const wchar_t ch = key.uChar.UnicodeChar;
        if (ch < 32 || ch == 127) continue;
        if (ch >= 0xD800 && ch <= 0xDBFF) { highSurrogate = ch; continue; }
        wchar_t chars[2] = {ch,0};
        int length = 1;
        if (ch >= 0xDC00 && ch <= 0xDFFF) {
            if (!highSurrogate) continue;
            chars[0]=highSurrogate; chars[1]=ch; length=2;
        }
        highSurrogate=0;
        char bytes[4]{};
        const int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,chars,length,bytes,4,nullptr,nullptr);
        if(n>0) for(unsigned i=0;i<key.wRepeatCount;++i) append(std::string(bytes,static_cast<std::size_t>(n)));
#else
        int key = KEY_NONE;
        if (terminalMode.active) {
            if (waitInputReady(0)) {
                unsigned char ch=0;
                if(read(STDIN_FILENO,&ch,1)==1) key=decodeByteOrEscape(ch);
                else key=KEY_EOF;
            }
        } else key=PollKey();
        if (key == KEY_NONE) { SleepMs(25); continue; }
        if (key == KEY_ENTER || key == KEY_EOF || key == 4) finished = true;
        else if (key == KEY_ESC) { line.clear(); finished = true; }
        else if (key == KEY_BACKSPACE) eraseLast();
        else if (key >= 32 && key <= 255 && key != 127) append(std::string(1,static_cast<char>(key)));
#endif
    }
    return line;
}

} // namespace caro::console
