#pragma once

#include <string>
#include <functional>

namespace caro::console {

// Bảng mã màu chuẩn 16 màu tương thích Windows Console Attribute (0..15)
enum class Color : int {
    Black = 0,
    Blue = 1,
    Green = 2,
    Cyan = 3,
    Red = 4,
    Magenta = 5,
    Yellow = 6,
    White = 7,
    Gray = 8,
    BrightBlue = 9,
    BrightGreen = 10,
    BrightCyan = 11,
    BrightRed = 12,
    BrightMagenta = 13,
    BrightYellow = 14,
    BrightWhite = 15
};

// Các mã phím đặc biệt trả về từ ReadKey() / PollKey()
constexpr int KEY_NONE = 0;
constexpr int KEY_BACKSPACE = 8;
constexpr int KEY_ENTER = 13;
constexpr int KEY_ESC = 27;
constexpr int KEY_UP = 1001;
constexpr int KEY_DOWN = 1002;
constexpr int KEY_LEFT = 1003;
constexpr int KEY_RIGHT = 1004;
constexpr int KEY_EOF = -1;

// Di chuyển con trỏ tới tọa độ (x = cột, y = dòng), gốc (0, 0) ở góc trên bên trái
void GotoXY(int x, int y);

// Thiết lập màu chữ (fg) và màu nền (bg)
void SetColor(Color fg, Color bg = Color::Black);
void SetColor(int fg, int bg = 0);

// Visible terminal dimensions in character cells.
struct WindowSize { int cols; int rows; };
WindowSize GetWindowSize();
bool SameSize(WindowSize a, WindowSize b);
void WriteAt(int x, int y, const std::string& text, Color fg = Color::Black, Color bg = Color::Black);

// Khôi phục màu mặc định của console
void ResetColor();

// Xóa toàn bộ màn hình và đưa con trỏ về (0, 0)
void ClearScreen();

// Ẩn / hiện con trỏ nhấp nháy trên console
void HideCursor();
void ShowCursor();

// Initialize UTF-8 on Windows; size arguments retained for compatibility, no forced resize.
void FixConsoleWindow(int widthCols = 112, int heightRows = 34);

// Đọc ngay một phím không cần chờ Enter (nhận cả phím mũi tên và Esc)
int ReadKey();

// Kiểm tra phím không chặn (trả về KEY_NONE nếu chưa có phím nào được nhấn)
int PollKey();

// Tạm dừng luồng hiện tại trong `ms` mili-giây
void SleepMs(int ms);

// Phát âm thanh ngắn (nếu `enabled == true`)
void Beep(int freqHz = 750, int durationMs = 90, bool enabled = true);

// Hiển thị lời nhắc `prompt`, bật con trỏ và đọc một dòng văn bản (nhập tên người chơi / tên file)
std::string ReadLine(const std::string& prompt);

// Resize-aware input page; render draws the heading, not the editable line.
std::string ReadLineResponsive(int row, const std::function<void(WindowSize)>& render);

} // namespace caro::console
