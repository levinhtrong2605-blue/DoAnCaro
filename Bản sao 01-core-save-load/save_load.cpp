#include "save_load.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

namespace caro::storage {

// Helper: Trim khoảng trắng đầu và cuối chuỗi
static std::string trim(const std::string& str) {
    auto start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    auto end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

bool isValidFilename(const std::string& filename) {
    std::string trimmed = trim(filename);
    if (trimmed.empty()) {
        return false;
    }

    // Không cho phép vượt quá 64 ký tự
    if (trimmed.length() > 64) {
        return false;
    }

    // Chống Path Traversal (..)
    if (trimmed.find("..") != std::string::npos) {
        return false;
    }

    // Các ký tự cấm trên Windows và các hệ thống tệp
    const std::string invalidChars = "/\\:*?\"<>|";
    for (char c : trimmed) {
        if (invalidChars.find(c) != std::string::npos) {
            return false;
        }
    }

    return true;
}

std::string normalizeFilename(const std::string& filename) {
    std::string trimmed = trim(filename);
    std::string ext = SAVE_EXTENSION;

    if (trimmed.length() >= ext.length()) {
        std::string currentExt = trimmed.substr(trimmed.length() - ext.length());
        std::string lowerCurrentExt = currentExt;
        std::transform(lowerCurrentExt.begin(), lowerCurrentExt.end(), lowerCurrentExt.begin(), [](unsigned char c) {
            return std::tolower(c);
        });

        if (lowerCurrentExt == ext) {
            return trimmed;
        }
    }

    return trimmed + ext;
}

std::string getSaveFilePath(const std::string& filename) {
    std::string norm = normalizeFilename(filename);
    fs::path saveDir(SAVE_DIRECTORY);
    fs::path filePath = saveDir / norm;
    return filePath.string();
}

bool fileExists(const std::string& filename) {
    if (!isValidFilename(filename)) {
        return false;
    }
    std::string fullPath = getSaveFilePath(filename);
    std::error_code ec;
    return fs::exists(fullPath, ec);
}

std::vector<std::string> listSavedGames() {
    std::vector<std::string> files;
    std::error_code ec;

    if (!fs::exists(SAVE_DIRECTORY, ec)) {
        return files;
    }

    for (const auto& entry : fs::directory_iterator(SAVE_DIRECTORY, ec)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            // Nếu có đuôi .caro thì ưu tiên lấy
            files.push_back(filename);
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

SaveResult saveGame(const caro::core::GameState& state, const std::string& filename, bool overwrite) {
    // 1. Kiểm tra tính hợp lệ của tên tệp
    if (!isValidFilename(filename)) {
        return {SaveCode::InvalidFilename, "Ten tap tin rong hoac chua ky tu khong hop le (.. / \\ : * ? \" < > |)."};
    }

    // 2. Tạo thư mục saves/ nếu chưa tồn tại
    std::error_code ec;
    if (!fs::exists(SAVE_DIRECTORY, ec)) {
        if (!fs::create_directories(SAVE_DIRECTORY, ec)) {
            return {SaveCode::CannotOpenFile, "Khong the tao thu muc saves/ de luu tru."};
        }
    }

    // 3. Kiểm tra ghi đè tệp cũ
    std::string fullPath = getSaveFilePath(filename);
    if (!overwrite && fs::exists(fullPath, ec)) {
        return {SaveCode::FileAlreadyExists, "Tap tin da ton tai. Vui long xac nhan truoc khi ghi de."};
    }

    // 4. Mở tệp để ghi
    std::ofstream outFile(fullPath, std::ios::out | std::ios::trunc);
    if (!outFile.is_open()) {
        return {SaveCode::CannotOpenFile, "Khong the mo tap tin de ghi du lieu."};
    }

    // 5. Ghi dữ liệu dạng văn bản rõ ràng
    outFile << FILE_MAGIC << "\n";
    outFile << "VERSION " << FILE_VERSION << "\n";
    outFile << "DIMENSIONS " << state.rows << " " << state.cols << "\n";
    outFile << "CURRENT_TURN " << static_cast<int>(state.currentTurn) << "\n";
    outFile << "MOVE_COUNT " << state.moveCount << "\n";
    outFile << "STATUS " << static_cast<int>(state.status) << "\n";
    outFile << "LAST_MOVE " << state.lastMove.row << " " << state.lastMove.col << "\n";
    outFile << "SCORES " << state.scorePlayer1 << " " << state.scorePlayer2 << " " << state.scoreDraw << "\n";
    outFile << "PLAYER1 " << state.player1Name << "\n";
    outFile << "PLAYER2 " << state.player2Name << "\n";
    outFile << "BOARD\n";

    for (int r = 0; r < state.rows; ++r) {
        for (int c = 0; c < state.cols; ++c) {
            char symbol = '.';
            if (state.board[r][c] == core::Cell::X) {
                symbol = 'X';
            } else if (state.board[r][c] == core::Cell::O) {
                symbol = 'O';
            }
            outFile << symbol << (c + 1 < state.cols ? " " : "");
        }
        outFile << "\n";
    }

    outFile.flush();
    if (!outFile.good()) {
        return {SaveCode::WriteError, "Da xay ra loi trong qua trinh ghi du lieu vao tap tin."};
    }

    outFile.close();
    return {SaveCode::Success, "Luu van co thanh cong vao " + fullPath};
}

LoadResult loadGame(const std::string& filename, caro::core::GameState& outState) {
    // 1. Kiểm tra tính hợp lệ của tên tệp
    if (!isValidFilename(filename)) {
        return {LoadCode::InvalidFilename, "Ten tap tin rong hoac chua ky tu khong hop le."};
    }

    // 2. Kiểm tra tệp có tồn tại không
    std::string fullPath = getSaveFilePath(filename);
    std::error_code ec;
    if (!fs::exists(fullPath, ec)) {
        return {LoadCode::FileNotFound, "Tap tin '" + filename + "' khong ton tai trong thu muc saves/."};
    }

    // 3. Mở tệp để đọc
    std::ifstream inFile(fullPath, std::ios::in);
    if (!inFile.is_open()) {
        return {LoadCode::CannotOpenFile, "Khong the mo tap tin de doc du lieu."};
    }

    // DÙNG BIẾN TẠM: Không làm ảnh hưởng ván hiện tại nếu việc tải gặp lỗi
    core::GameState tempState;

    // 4. Kiểm tra Header Magic
    std::string magic;
    if (!(inFile >> magic) || magic != FILE_MAGIC) {
        return {LoadCode::CorruptedHeader, "Tap tin khong hop le: Thieu hoac sai ma nhan dien FILE_MAGIC."};
    }

    // 5. Kiểm tra phiên bản
    std::string tag;
    int version = 0;
    if (!(inFile >> tag >> version) || tag != "VERSION") {
        return {LoadCode::CorruptedHeader, "Tap tin khong hop le: Dinh dang phien ban sai."};
    }
    if (version != FILE_VERSION) {
        return {LoadCode::UnsupportedVersion, "Phien ban file khong duoc ho tro (ho tro phien ban " + std::to_string(FILE_VERSION) + ")."};
    }

    // 6. Đọc kích thước
    int rows = 0, cols = 0;
    if (!(inFile >> tag >> rows >> cols) || tag != "DIMENSIONS") {
        return {LoadCode::InvalidDimensions, "Khong doc duoc kich thuoc ban co hop le."};
    }
    if (rows < core::MIN_BOARD_SIZE || rows > core::MAX_BOARD_SIZE ||
        cols < core::MIN_BOARD_SIZE || cols > core::MAX_BOARD_SIZE) {
        return {LoadCode::InvalidDimensions, "Kich thuoc ban co ngoai pham vi cho phep (5 - 30)."};
    }
    tempState.rows = rows;
    tempState.cols = cols;

    // 7. Đọc CURRENT_TURN
    int turnVal = 0;
    if (!(inFile >> tag >> turnVal) || tag != "CURRENT_TURN") {
        return {LoadCode::InvalidData, "Dinh dang luot choi khong hop le."};
    }
    if (turnVal != static_cast<int>(core::Player::PlayerX) &&
        turnVal != static_cast<int>(core::Player::PlayerO)) {
        return {LoadCode::InvalidData, "Gia tri nguoi choi khong hop le."};
    }
    tempState.currentTurn = static_cast<core::Player>(turnVal);

    // 8. Đọc MOVE_COUNT
    int moves = 0;
    if (!(inFile >> tag >> moves) || tag != "MOVE_COUNT" || moves < 0) {
        return {LoadCode::InvalidData, "Dinh dang so nuoc di khong hop le."};
    }
    tempState.moveCount = moves;

    // 9. Đọc STATUS
    int statusVal = 0;
    if (!(inFile >> tag >> statusVal) || tag != "STATUS" || statusVal < 0 || statusVal > 3) {
        return {LoadCode::InvalidData, "Dinh dang trang thai van co khong hop le."};
    }
    tempState.status = static_cast<core::GameStatus>(statusVal);

    // 10. Đọc LAST_MOVE
    int lmRow = -1, lmCol = -1;
    if (!(inFile >> tag >> lmRow >> lmCol) || tag != "LAST_MOVE") {
        return {LoadCode::InvalidData, "Dinh dang nuoc di gan nhat khong hop le."};
    }
    tempState.lastMove = {lmRow, lmCol};

    // 11. Đọc SCORES
    int s1 = 0, s2 = 0, sDraw = 0;
    if (!(inFile >> tag >> s1 >> s2 >> sDraw) || tag != "SCORES" || s1 < 0 || s2 < 0 || sDraw < 0) {
        return {LoadCode::InvalidData, "Dinh dang ti so tran dau khong hop le."};
    }
    tempState.scorePlayer1 = s1;
    tempState.scorePlayer2 = s2;
    tempState.scoreDraw = sDraw;

    // 12. Đọc PLAYER1 và PLAYER2
    if (!(inFile >> tag) || tag != "PLAYER1") {
        return {LoadCode::InvalidData, "Thieu thong tin Player 1."};
    }
    std::string p1;
    std::getline(inFile, p1);
    tempState.player1Name = trim(p1);
    if (tempState.player1Name.empty()) {
        tempState.player1Name = "Player 1";
    }

    if (!(inFile >> tag) || tag != "PLAYER2") {
        return {LoadCode::InvalidData, "Thieu thong tin Player 2."};
    }
    std::string p2;
    std::getline(inFile, p2);
    tempState.player2Name = trim(p2);
    if (tempState.player2Name.empty()) {
        tempState.player2Name = "Player 2";
    }

    // 13. Đọc BOARD
    if (!(inFile >> tag) || tag != "BOARD") {
        return {LoadCode::InvalidData, "Thieu the bat dau BOARD."};
    }

    tempState.board.assign(rows, std::vector<core::Cell>(cols, core::Cell::Empty));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            char ch = 0;
            if (!(inFile >> ch)) {
                return {LoadCode::UnexpectedEOF, "Tap tin bi dut quang khi dang doc ban co."};
            }
            if (ch == '.') {
                tempState.board[r][c] = core::Cell::Empty;
            } else if (ch == 'X') {
                tempState.board[r][c] = core::Cell::X;
            } else if (ch == 'O') {
                tempState.board[r][c] = core::Cell::O;
            } else {
                return {LoadCode::InvalidData, "Ky tu quan co '" + std::string(1, ch) + "' khong hop le."};
            }
        }
    }

    // 14. Kiểm tra tính toàn vẹn và logic của GameState
    if (!core::isValidGameState(tempState)) {
        return {LoadCode::InvalidData, "Du lieu van co bi mau thuan logic (so quan cờ, luot di hoac toa do cuoi)."};
    }

    // 15. TẤT CẢ ĐỀU HỢP LỆ -> Thay thế trạng thái hiện tại
    outState = tempState;
    return {LoadCode::Success, "Tai van co thanh cong tu " + fullPath};
}

} // namespace caro::storage
