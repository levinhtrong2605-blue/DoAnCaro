#include "save_load.hpp"
#include "win_checker.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

namespace caro::storage {

namespace {

constexpr std::size_t MIN_FILENAME_STEM_LEN = 1;
constexpr std::size_t MAX_FILENAME_STEM_LEN = 30;

std::string trim(const std::string& str) {
    const auto start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) {
        return "";
    }
    const auto end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

bool isAllowedFilenameChar(char c) {
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           c == '_' || c == '-';
}

// Tách phần đuôi .caro (không phân biệt hoa thường) nếu có để lấy tên gốc
std::string stripCaroExtension(const std::string& name) {
    const std::string ext = SAVE_EXTENSION;
    if (name.size() >= ext.size()) {
        std::string tail = name.substr(name.size() - ext.size());
        std::transform(tail.begin(), tail.end(), tail.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (tail == ext) {
            return name.substr(0, name.size() - ext.size());
        }
    }
    return name;
}

} // namespace

bool isValidFilename(const std::string& filename) {
    if (filename.empty()) {
        return false;
    }

    // Không chấp nhận khoảng trắng ở đầu/cuối hay bên trong; tách đuôi .caro nếu người dùng truyền kèm
    const std::string stem = stripCaroExtension(filename);

    if (stem.size() < MIN_FILENAME_STEM_LEN || stem.size() > MAX_FILENAME_STEM_LEN) {
        return false;
    }

    for (char c : stem) {
        if (!isAllowedFilenameChar(c)) {
            return false;
        }
    }

    return true;
}

std::string normalizeFilename(const std::string& filename) {
    const std::string trimmed = trim(filename);
    const std::string stem = stripCaroExtension(trimmed);
    return stem + SAVE_EXTENSION;
}

std::string getSaveFilePath(const std::string& filename) {
    const std::string norm = normalizeFilename(filename);
    const fs::path saveDir(SAVE_DIRECTORY);
    const fs::path filePath = saveDir / norm;
    return filePath.string();
}

bool fileExists(const std::string& filename) {
    if (!isValidFilename(filename)) {
        return false;
    }
    const std::string fullPath = getSaveFilePath(filename);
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
            const std::string filename = entry.path().filename().string();
            if (isValidFilename(filename) && entry.path().extension() == SAVE_EXTENSION) {
                files.push_back(filename);
            }
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

SaveResult saveGame(const caro::core::GameState& state, const std::string& filename, bool overwrite) {
    // 1. Kiểm tra tính hợp lệ của tên tệp ([A-Za-z0-9_-], 1..30 ký tự)
    if (!isValidFilename(filename)) {
        return {SaveCode::InvalidFilename, "Ten tap tin khong hop le (chi cho phep A-Z, a-z, 0-9, _, -, do dai 1-30 ky tu)."};
    }

    // 2. Làm sạch tên người chơi: loại bỏ \r \n, giới hạn 20 ký tự, không để rỗng
    const std::string safePlayer1 = core::sanitizePlayerName(state.player1Name, "Player 1");
    const std::string safePlayer2 = core::sanitizePlayerName(state.player2Name, "Player 2");

    // 3. Tạo thư mục saves/ nếu chưa tồn tại
    std::error_code ec;
    if (!fs::exists(SAVE_DIRECTORY, ec)) {
        if (!fs::create_directories(SAVE_DIRECTORY, ec)) {
            return {SaveCode::CannotOpenFile, "Khong the tao thu muc saves/ de luu tru."};
        }
    }

    // 4. Kiểm tra ghi đè tệp cũ
    const std::string fullPath = getSaveFilePath(filename);
    if (!overwrite && fs::exists(fullPath, ec)) {
        return {SaveCode::FileAlreadyExists, "Tap tin da ton tai. Vui long xac nhan truoc khi ghi de."};
    }

    // 5. Mở tệp để ghi
    std::ofstream outFile(fullPath, std::ios::out | std::ios::trunc);
    if (!outFile.is_open()) {
        return {SaveCode::CannotOpenFile, "Khong the mo tap tin de ghi du lieu."};
    }

    // 6. Ghi dữ liệu dạng văn bản rõ ràng
    outFile << FILE_MAGIC << "\n";
    outFile << "VERSION " << FILE_VERSION << "\n";
    outFile << "DIMENSIONS " << state.rows << " " << state.cols << "\n";
    outFile << "CURRENT_TURN " << static_cast<int>(state.currentTurn) << "\n";
    outFile << "MOVE_COUNT " << state.moveCount << "\n";
    outFile << "STATUS " << static_cast<int>(state.status) << "\n";
    outFile << "LAST_MOVE " << state.lastMove.row << " " << state.lastMove.col << "\n";
    outFile << "SCORES " << state.scorePlayer1 << " " << state.scorePlayer2 << " " << state.scoreDraw << "\n";
    outFile << "PLAYER1 " << safePlayer1 << "\n";
    outFile << "PLAYER2 " << safePlayer2 << "\n";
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
    return {SaveCode::Success, "Da luu van co vao " + fullPath};
}

LoadResult loadGame(const std::string& filename, caro::core::GameState& outState) {
    // 1. Kiểm tra tính hợp lệ của tên tệp
    if (!isValidFilename(filename)) {
        return {LoadCode::InvalidFilename, "Ten tap tin khong hop le (chi cho phep A-Z, a-z, 0-9, _, -, 1-30 ky tu)."};
    }

    // 2. Kiểm tra tệp có tồn tại không
    const std::string fullPath = getSaveFilePath(filename);
    std::error_code ec;
    if (!fs::exists(fullPath, ec)) {
        return {LoadCode::FileNotFound, "Tap tin '" + filename + "' khong ton tai trong thu muc saves/."};
    }

    // 3. Mở tệp để đọc
    std::ifstream inFile(fullPath, std::ios::in);
    if (!inFile.is_open()) {
        return {LoadCode::CannotOpenFile, "Khong the mo tap tin de doc du lieu."};
    }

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
    int rows = 0;
    int cols = 0;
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
    int lmRow = -1;
    int lmCol = -1;
    if (!(inFile >> tag >> lmRow >> lmCol) || tag != "LAST_MOVE") {
        return {LoadCode::InvalidData, "Dinh dang nuoc di gan nhat khong hop le."};
    }
    tempState.lastMove = {lmRow, lmCol};

    // 11. Đọc SCORES
    int s1 = 0;
    int s2 = 0;
    int sDraw = 0;
    if (!(inFile >> tag >> s1 >> s2 >> sDraw) || tag != "SCORES" || s1 < 0 || s2 < 0 || sDraw < 0) {
        return {LoadCode::InvalidData, "Dinh dang ti so tran dau khong hop le."};
    }
    tempState.scorePlayer1 = s1;
    tempState.scorePlayer2 = s2;
    tempState.scoreDraw = sDraw;

    // 12. Đọc PLAYER1 và PLAYER2 (từ chối nếu rỗng hoặc quá 20 ký tự)
    std::string dummyLine;
    std::getline(inFile, dummyLine); // Đọc hết phần newline sau SCORES

    std::string lineP1;
    if (!std::getline(inFile, lineP1)) {
        return {LoadCode::InvalidData, "Thieu thong tin Player 1."};
    }
    if (lineP1.rfind("PLAYER1", 0) != 0 || (lineP1.size() > 7 && lineP1[7] != ' ' && lineP1[7] != '\t')) {
        return {LoadCode::InvalidData, "Thieu the PLAYER1."};
    }
    const std::string p1Raw = (lineP1.size() > 7) ? trim(lineP1.substr(7)) : "";
    if (p1Raw.empty() || p1Raw.size() > core::MAX_PLAYER_NAME_LENGTH) {
        return {LoadCode::InvalidData, "Ten Player 1 rong hoac vuot qua 20 ky tu."};
    }
    tempState.player1Name = core::sanitizePlayerName(p1Raw, "");
    if (tempState.player1Name.empty()) {
        return {LoadCode::InvalidData, "Ten Player 1 khong hop le."};
    }

    std::string lineP2;
    if (!std::getline(inFile, lineP2)) {
        return {LoadCode::InvalidData, "Thieu thong tin Player 2."};
    }
    if (lineP2.rfind("PLAYER2", 0) != 0 || (lineP2.size() > 7 && lineP2[7] != ' ' && lineP2[7] != '\t')) {
        return {LoadCode::InvalidData, "Thieu the PLAYER2."};
    }
    const std::string p2Raw = (lineP2.size() > 7) ? trim(lineP2.substr(7)) : "";
    if (p2Raw.empty() || p2Raw.size() > core::MAX_PLAYER_NAME_LENGTH) {
        return {LoadCode::InvalidData, "Ten Player 2 rong hoac vuot qua 20 ky tu."};
    }
    tempState.player2Name = core::sanitizePlayerName(p2Raw, "");
    if (tempState.player2Name.empty()) {
        return {LoadCode::InvalidData, "Ten Player 2 khong hop le."};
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

    // 14. Từ chối nếu còn dữ liệu không phải khoảng trắng sau bàn cờ
    char trailingChar = 0;
    if (inFile >> trailingChar) {
        return {LoadCode::InvalidData, "Tap tin chua du lieu du thua sau ban co."};
    }

    // 15. Kiểm tra tính toàn vẹn cơ bản của GameState
    if (!core::isValidGameState(tempState)) {
        return {LoadCode::InvalidData, "Du lieu van co mau thuan logic (so quan, luot di hoac toa do cuoi)."};
    }

    // 16. Kiểm tra trạng thái kết quả ván cờ bằng checker của TV02
    if (tempState.status == core::GameStatus::XWon) {
        const bool validLastMoveWin =
            core::isValidPosition(tempState, tempState.lastMove.row, tempState.lastMove.col) &&
            core::getCell(tempState, tempState.lastMove.row, tempState.lastMove.col) == core::Cell::X &&
            !rules::findWinningLine(tempState, tempState.lastMove).empty();
        if (!validLastMoveWin && !rules::hasWinningLine(tempState, core::Cell::X)) {
            return {LoadCode::InvalidData, "Trang thai XWon nhung khong co chuoi thang cua X tren ban co."};
        }
    } else if (tempState.status == core::GameStatus::OWon) {
        const bool validLastMoveWin =
            core::isValidPosition(tempState, tempState.lastMove.row, tempState.lastMove.col) &&
            core::getCell(tempState, tempState.lastMove.row, tempState.lastMove.col) == core::Cell::O &&
            !rules::findWinningLine(tempState, tempState.lastMove).empty();
        if (!validLastMoveWin && !rules::hasWinningLine(tempState, core::Cell::O)) {
            return {LoadCode::InvalidData, "Trang thai OWon nhung khong co chuoi thang cua O tren ban co."};
        }
    } else if (tempState.status == core::GameStatus::Draw) {
        if (!rules::isBoardFull(tempState)) {
            return {LoadCode::InvalidData, "Trang thai Draw nhung ban co chua day."};
        }
    } else if (tempState.status == core::GameStatus::Playing) {
        if (rules::isBoardFull(tempState)) {
            return {LoadCode::InvalidData, "Trang thai Playing nhung ban co da day."};
        }
    }

    // 17. Hợp lệ hoàn toàn -> gán vào outState
    outState = tempState;
    return {LoadCode::Success, "Tai van co thanh cong tu " + fullPath};
}

} // namespace caro::storage
