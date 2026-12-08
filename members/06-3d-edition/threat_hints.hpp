#pragma once
#include "game_state.hpp"
#include "win_checker.hpp"
#include <vector>

// Thành viên 06 (bản 3D) sở hữu file này.
//
// Mục đích:
// - Phân tích bàn cờ để gợi ý "nước nguy hiểm" cho người đang tới lượt.
// - Thuần logic: không phụ thuộc raylib, nên kiểm thử được bằng qa/test_threat_hints.cpp.

namespace caro::hints {

enum class Level {
    OwnWin = 0,      // Đặt vào đây là thắng ngay (gợi ý tấn công)
    BlockFive = 1,   // Đối thủ đặt vào đây sẽ thắng: phải chặn ngay
    BlockOpenFour = 2, // Đối thủ đặt vào đây tạo bốn quân mở hai đầu (không chặn được)
    BlockOpenThree = 3 // Đối thủ đặt vào đây tạo ba quân mở hai đầu
};

struct Hint {
    core::Position pos;
    Level level;
};

// Trả về danh sách gợi ý, sắp theo mức độ (OwnWin trước, OpenThree sau).
// Không thay đổi `state`. Trả về rỗng khi ván đã kết thúc.
std::vector<Hint> analyze(const core::GameState& state, const rules::Settings& settings);

// Độ dài chuỗi liên tiếp của `stone` đi qua (row,col) theo hướng (dr,dc), cùng số đầu còn trống.
// Ô (row,col) được coi như đã có `stone`.
struct Run { int length{0}; int openEnds{0}; };
Run runThrough(const core::GameState& state, int row, int col, int dr, int dc, core::Cell stone);

} // namespace caro::hints
