# HỢP ĐỒNG GIAO DIỆN GIỮA CÁC MODULE (`INTERFACES.md`)
> **Đồ án Cơ sở lập trình – Nhóm 10 (KHTN ĐHQG-HCM)**

Tài liệu này định nghĩa đầy đủ chữ ký hàm, kiểu dữ liệu dùng chung và chiều phụ thuộc giữa các module trong dự án. Không module nào tạo `GameState` thứ hai hay dùng biến toàn cục khả biến.

---

## 1. Sơ đồ phụ thuộc kiến trúc

```text
                  +-------------------------------+
                  |   05-menu-integration (app)   |
                  |  main.cpp / application / menu|
                  +---------------+---------------+
                                  |
          +-----------------------+-----------------------+
          |                       |                       |
          v                       v                       v
+-------------------+   +-------------------+   +-------------------+
| 04-gameplay-stats |   |03-effects-render  |   |  02-game-rules    |
| HUD & Statistics  |   | Board & Effects   |   | Rules & WinCheck  |
+---------+---------+   +---------+---------+   +---------+---------+
          |                       |                       |
          +-----------+-----------+                       |
                      |                                   |
                      v                                   v
            +-------------------+               +-------------------+
            |  common/console   |               | 01-core-save-load |
            | Win32 / POSIX I/O |               | GameState & File  |
            +-------------------+               +-------------------+
```

---

## 2. Module 01 – Core & Storage (`members/01-core-save-load/`)

### 2.1. `game_state.hpp` (`namespace caro::core`)

```cpp
namespace caro::core {

constexpr int DEFAULT_BOARD_SIZE = 12;
constexpr int MIN_BOARD_SIZE = 5;
constexpr int MAX_BOARD_SIZE = 30;
constexpr std::size_t MAX_PLAYER_NAME_LENGTH = 20;

enum class Cell : int8_t { Empty = 0, X = 1, O = 2 };
enum class Player : int8_t { PlayerX = 1, PlayerO = 2 };
enum class GameStatus : int8_t { Playing = 0, XWon = 1, OWon = 2, Draw = 3 };

struct Position {
    int row{-1};
    int col{-1};
    bool operator==(const Position& other) const;
    bool operator!=(const Position& other) const;
};

struct GameState {
    int rows{DEFAULT_BOARD_SIZE};
    int cols{DEFAULT_BOARD_SIZE};
    std::vector<std::vector<Cell>> board;
    Player currentTurn{Player::PlayerX};
    int moveCount{0};
    GameStatus status{GameStatus::Playing};
    Position lastMove{-1, -1};

    std::string player1Name{"Player 1"};
    std::string player2Name{"Player 2"};
    int scorePlayer1{0};
    int scorePlayer2{0};
    int scoreDraw{0};
};

void initGame(GameState& state, int rows = DEFAULT_BOARD_SIZE, int cols = DEFAULT_BOARD_SIZE);
void resetGame(GameState& state);
void resetScores(GameState& state);
bool isValidPosition(const GameState& state, int row, int col);
Cell getCell(const GameState& state, int row, int col);
bool setCell(GameState& state, int row, int col, Cell value);
bool isValidGameState(const GameState& state);
void switchTurn(GameState& state);
Player getOpponent(Player player);
Cell playerToCell(Player player);
Player cellToPlayer(Cell cell);
char cellToChar(Cell cell);
std::string statusToString(GameStatus status);
std::string sanitizePlayerName(const std::string& rawName, const std::string& fallback = "Player");

} // namespace caro::core
```

### 2.2. `save_load.hpp` (`namespace caro::storage`)

```cpp
namespace caro::storage {

inline constexpr const char* SAVE_DIRECTORY = "saves";
inline constexpr const char* SAVE_EXTENSION = ".caro";
inline constexpr const char* FILE_MAGIC = "CARO_SAVE";
inline constexpr int FILE_VERSION = 1;

enum class SaveCode { Success, InvalidFilename, FileAlreadyExists, CannotOpenFile, WriteError };
struct SaveResult {
    SaveCode code{SaveCode::Success};
    std::string message;
    bool isSuccess() const;
};

enum class LoadCode {
    Success, InvalidFilename, FileNotFound, CannotOpenFile,
    CorruptedHeader, UnsupportedVersion, InvalidDimensions, InvalidData, UnexpectedEOF
};
struct LoadResult {
    LoadCode code{LoadCode::Success};
    std::string message;
    bool isSuccess() const;
};

bool isValidFilename(const std::string& filename);
std::string normalizeFilename(const std::string& filename);
std::string getSaveFilePath(const std::string& filename);
bool fileExists(const std::string& filename);
std::vector<std::string> listSavedGames();
SaveResult saveGame(const caro::core::GameState& state, const std::string& filename, bool overwrite = false);
LoadResult loadGame(const std::string& filename, caro::core::GameState& outState);

} // namespace caro::storage
```

---

## 3. Platform Layer (`common/console.hpp`, `namespace caro::console`)

```cpp
namespace caro::console {

enum class Color : int {
    Black = 0, Blue = 1, Green = 2, Cyan = 3, Red = 4, Magenta = 5, Yellow = 6, White = 7,
    Gray = 8, BrightBlue = 9, BrightGreen = 10, BrightCyan = 11, BrightRed = 12,
    BrightMagenta = 13, BrightYellow = 14, BrightWhite = 15
};

constexpr int KEY_NONE = 0;
constexpr int KEY_BACKSPACE = 8;
constexpr int KEY_ENTER = 13;
constexpr int KEY_ESC = 27;
constexpr int KEY_UP = 1001;
constexpr int KEY_DOWN = 1002;
constexpr int KEY_LEFT = 1003;
constexpr int KEY_RIGHT = 1004;
constexpr int KEY_EOF = -1;

void GotoXY(int x, int y);
void SetColor(Color fg, Color bg = Color::Black);
void SetColor(int fg, int bg = 0);
void ResetColor();
void ClearScreen();
void HideCursor();
void ShowCursor();
void FixConsoleWindow(int widthCols = 112, int heightRows = 34);
int ReadKey();
int PollKey();
void SleepMs(int ms);
void Beep(int freqHz = 750, int durationMs = 90, bool enabled = true);
std::string ReadLine(const std::string& prompt);

} // namespace caro::console
```

---

## 4. Module 02 – Luật chơi (`members/02-game-rules/`, `namespace caro::rules`)

```cpp
namespace caro::rules {

constexpr int WIN_LENGTH = 5;

struct Settings {
    bool blockBothEnds{false}; // Luật chặn 2 đầu (mặc định tắt)
    bool soundEnabled{true};   // Âm thanh Beep (mặc định bật)
};

enum class MoveResult { Ok, OutOfBounds, Occupied, GameOver };

MoveResult placeMove(
    caro::core::GameState& state,
    int row,
    int col,
    const Settings& settings = Settings{});

std::vector<caro::core::Position> findWinningLine(
    const caro::core::GameState& state,
    caro::core::Position last,
    const Settings& settings = Settings{});

bool hasWinningLine(
    const caro::core::GameState& state,
    caro::core::Cell stone,
    const Settings& settings = Settings{});

bool isBoardFull(const caro::core::GameState& state);
int countStones(const caro::core::GameState& state, caro::core::Cell stone);

} // namespace caro::rules
```

---

## 5. Module 03 – Render & Hiệu ứng (`members/03-effects-rendering/`, `namespace caro::ui`)

```cpp
namespace caro::ui {

constexpr int BOARD_ORIGIN_X = 4;
constexpr int BOARD_ORIGIN_Y = 2;
constexpr int CELL_WIDTH = 4;
constexpr int CELL_HEIGHT = 2;
constexpr int HUD_ORIGIN_X = 56;
constexpr int HUD_ORIGIN_Y = 1;
constexpr int PROMPT_ORIGIN_X = 2;
constexpr int PROMPT_ORIGIN_Y = 28;

void drawBoardFrame(const caro::core::GameState& state, caro::core::Position cursor = {-1, -1});
void drawCell(const caro::core::GameState& state, int row, int col, bool isCursor = false);
void drawCursor(
    const caro::core::GameState& state,
    caro::core::Position oldCursor,
    caro::core::Position newCursor);
void drawCellStyled(
    int row, int col, const std::string& threeChars,
    caro::console::Color fg, caro::console::Color bg);
void clearPromptArea(int startY = PROMPT_ORIGIN_Y, int lineCount = 5, int width = 106);

void playResultEffect(
    const caro::core::GameState& state,
    const std::vector<caro::core::Position>& winningLine,
    bool soundEnabled = true);

} // namespace caro::ui
```

---

## 6. Module 04 – HUD & Thống kê (`members/04-gameplay-ui-stats/`)

```cpp
namespace caro::ui {
void drawHud(const caro::core::GameState& state, const std::string& message = "");
} // namespace caro::ui

namespace caro::stats {
void recordResult(caro::core::GameState& state);
bool recordResult(caro::core::GameState& state, bool& resultRecorded);
} // namespace caro::stats
```

---

## 7. Module 05 – Menu & Điều phối ứng dụng (`members/05-menu-integration/`, `namespace caro::app`)

```cpp
namespace caro::app {

enum class MenuAction { NewGame, LoadGame, Settings, Help, Exit };

MenuAction ShowMainMenu(int& selectedIndex, const std::string& notice = "");
void PromptPlayerNames(std::string& outPlayer1, std::string& outPlayer2);
std::string PromptLoadFilenameFromMenu();
void ShowSettingsMenu(caro::rules::Settings& settings);
void ShowHelpScreen();

int ApplicationRun();

} // namespace caro::app
```
