#pragma once

#include "game_state.hpp"
#include <string>
#include <vector>

// Thành viên 01 sở hữu file này.
//
// Mục đích:
// - Khai báo giao diện lưu và tải GameState.
// - Quy định cấu trúc kết quả thành công/thất bại và thông báo lỗi chi tiết cho UI.
// - Quy định đặc tả định dạng file save (Magic string, File version).
//
// Yêu cầu an toàn:
// - Chỉ lưu trong thư mục saves/.
// - Từ chối tên rỗng, "..", '/', '\\' và ':'.
// - Load vào biến tạm, kiểm tra hoàn toàn qua isValidGameState rồi mới thay state hiện tại.
// - Không in trực tiếp ra console trong module storage.

namespace caro::storage {

inline constexpr const char* SAVE_DIRECTORY = "saves";
inline constexpr const char* SAVE_EXTENSION = ".caro";
inline constexpr const char* FILE_MAGIC = "CARO_SAVE";
inline constexpr int FILE_VERSION = 1;

// Mã kết quả khi Lưu game
enum class SaveCode {
    Success,
    InvalidFilename,
    FileAlreadyExists,
    CannotOpenFile,
    WriteError
};

struct SaveResult {
    SaveCode code{SaveCode::Success};
    std::string message;

    bool isSuccess() const {
        return code == SaveCode::Success;
    }
};

// Mã kết quả khi Tải game
enum class LoadCode {
    Success,
    InvalidFilename,
    FileNotFound,
    CannotOpenFile,
    CorruptedHeader,
    UnsupportedVersion,
    InvalidDimensions,
    InvalidData,
    UnexpectedEOF
};

struct LoadResult {
    LoadCode code{LoadCode::Success};
    std::string message;

    bool isSuccess() const {
        return code == LoadCode::Success;
    }
};

// Kiểm tra tính hợp lệ và an toàn của tên tệp (chống path traversal "..", "/", "\\", ":")
bool isValidFilename(const std::string& filename);

// Chuẩn hóa tên tệp: tự động thêm đuôi .caro nếu chưa có
std::string normalizeFilename(const std::string& filename);

// Lấy đường dẫn đầy đủ của file save trong thư mục saves/
std::string getSaveFilePath(const std::string& filename);

// Kiểm tra xem file save đã tồn tại trong thư mục saves/ chưa
bool fileExists(const std::string& filename);

// Liệt kê danh sách tên các file save hiện có trong thư mục saves/ (hỗ trợ menu TV05)
std::vector<std::string> listSavedGames();

// Lưu GameState vào tệp. Nếu overwrite = false và file đã tồn tại, trả về FileAlreadyExists
SaveResult saveGame(const caro::core::GameState& state, const std::string& filename, bool overwrite = false);

// Tải GameState từ tệp vào biến tạm; kiểm tra tính toàn vẹn rồi mới gán vào outState
LoadResult loadGame(const std::string& filename, caro::core::GameState& outState);

} // namespace caro::storage
