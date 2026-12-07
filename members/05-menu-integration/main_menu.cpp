#include "main_menu.hpp"
#include "console.hpp"
#include "game_state.hpp"
#include "save_load.hpp"
#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace caro::app {

namespace {

constexpr int MENU_LEFT = 18;
constexpr std::size_t BOX_WIDTH = 72;

std::string centerInBox(const std::string& text, std::size_t width = BOX_WIDTH) {
    if (text.size() >= width) {
        return text.substr(0, width);
    }
    const std::size_t left = (width - text.size()) / 2;
    const std::size_t right = width - text.size() - left;
    return std::string(left, ' ') + text + std::string(right, ' ');
}

std::string padRightInBox(const std::string& text, std::size_t width = BOX_WIDTH) {
    if (text.size() >= width) {
        return text.substr(0, width);
    }
    return text + std::string(width - text.size(), ' ');
}

void drawTitleBanner(int topY) {
    const char* const logo[6] = {
        "   _____          _____   ____     _____ ____  _   _  _____  ____  _      ______ ",
        "  / ____|   /\\   |  __ \\ / __ \\   / ____/ __ \\| \\ | |/ ____|/ __ \\| |    |  ____|",
        " | |       /  \\  | |__) | |  | | | |   | |  | |  \\| | (___ | |  | | |    | |__   ",
        " | |      / /\\ \\ |  _  /| |  | | | |   | |  | | . ` |\\___ \\| |  | | |    |  __|  ",
        " | |____ / ____ \\| | \\ \\| |__| | | |___| |__| | |\\  |____) | |__| | |____| |____ ",
        "  \\_____/_/    \\_\\_|  \\_\\\\____/   \\_____\\____/|_| \\_|_____/ \\____/|______|______|"
    };

    for (int i = 0; i < 6; ++i) {
        console::GotoXY(14, topY + i);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << logo[i];
    }
    console::GotoXY(MENU_LEFT, topY + 7);
    console::SetColor(console::Color::BrightYellow, console::Color::Black);
    std::cout << centerInBox("DO AN CO SO LAP TRINH - NHOM 10 - KHTN DHQG-HCM");
    console::ResetColor();
}

bool isUpKey(int key) {
    return key == console::KEY_UP || key == 'w' || key == 'W';
}

bool isDownKey(int key) {
    return key == console::KEY_DOWN || key == 's' || key == 'S';
}

void renderMainMenuItems(int selectedIndex, const std::string& notice) {
    constexpr int BOX_TOP = 10;
    const char* const items[5] = {
        "1. New Game   (Bat dau phien dau moi)",
        "2. Load Game  (Tai van co da luu)    ",
        "3. Settings   (Tuy chinh luat & am)  ",
        "4. Help       (Luat choi & phim tat) ",
        "5. Exit       (Thoat chuong trinh)   "
    };

    const std::string border = "+" + std::string(BOX_WIDTH, '=') + "+";
    console::GotoXY(MENU_LEFT, BOX_TOP);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << border;

    console::GotoXY(MENU_LEFT, BOX_TOP + 1);
    std::cout << "|";
    console::SetColor(console::Color::BrightWhite, console::Color::Black);
    std::cout << centerInBox("MENU CHINH (Dung W/S hoac Mui ten de chon, Enter de xac nhan)");
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << "|";

    console::GotoXY(MENU_LEFT, BOX_TOP + 2);
    std::cout << "+" << std::string(BOX_WIDTH, '-') << "+";

    for (int i = 0; i < 5; ++i) {
        console::GotoXY(MENU_LEFT, BOX_TOP + 3 + i * 2);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";

        const bool active = (i == selectedIndex);
        if (active) {
            console::SetColor(console::Color::Black, console::Color::BrightYellow);
            const std::string text = std::string("  >> ") + items[i] + " <<  ";
            std::cout << centerInBox(text);
        } else {
            console::SetColor(console::Color::White, console::Color::Black);
            const std::string text = std::string("     ") + items[i] + "     ";
            std::cout << centerInBox(text);
        }

        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";

        if (i < 4) {
            console::GotoXY(MENU_LEFT, BOX_TOP + 4 + i * 2);
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|" << std::string(BOX_WIDTH, ' ') << "|";
        }
    }

    console::GotoXY(MENU_LEFT, BOX_TOP + 12);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << border;

    // Dòng thông báo dưới Menu (ví dụ lỗi tải file)
    console::GotoXY(MENU_LEFT, BOX_TOP + 14);
    if (!notice.empty()) {
        console::SetColor(console::Color::BrightRed, console::Color::Black);
        std::cout << padRightInBox("[THONG BAO] " + notice, BOX_WIDTH + 2);
    } else {
        console::ResetColor();
        std::cout << std::string(BOX_WIDTH + 2, ' ');
    }
    console::ResetColor();
    std::cout << std::flush;
}

} // namespace

MenuAction ShowMainMenu(int& selectedIndex, const std::string& notice) {
    if (selectedIndex < 0 || selectedIndex > 4) {
        selectedIndex = 0;
    }

    console::ClearScreen();
    console::HideCursor();
    drawTitleBanner(1);
    renderMainMenuItems(selectedIndex, notice);

    // Vẽ lại toàn bộ khi cửa sổ đổi kích thước để menu luôn nằm giữa
    auto redrawAll = [&]() {
        console::ClearScreen();
        drawTitleBanner(1);
        renderMainMenuItems(selectedIndex, notice);
    };

    while (true) {
        const int key = console::ReadKeyWithResize(redrawAll);
        if (key == console::KEY_EOF) {
            return MenuAction::Exit;
        }
        if (isUpKey(key)) {
            selectedIndex = (selectedIndex + 4) % 5;
            renderMainMenuItems(selectedIndex, notice);
        } else if (isDownKey(key)) {
            selectedIndex = (selectedIndex + 1) % 5;
            renderMainMenuItems(selectedIndex, notice);
        } else if (key >= '1' && key <= '5') {
            selectedIndex = key - '1';
            renderMainMenuItems(selectedIndex, notice);
            break;
        } else if (key == console::KEY_ENTER) {
            break;
        } else if (key == console::KEY_ESC) {
            return MenuAction::Exit;
        }
    }

    switch (selectedIndex) {
        case 0: return MenuAction::NewGame;
        case 1: return MenuAction::LoadGame;
        case 2: return MenuAction::Settings;
        case 3: return MenuAction::Help;
        case 4:
        default: return MenuAction::Exit;
    }
}

void PromptPlayerNames(std::string& outPlayer1, std::string& outPlayer2) {
    console::ClearScreen();
    drawTitleBanner(1);

    const std::string border = "+" + std::string(BOX_WIDTH, '-') + "+";
    console::GotoXY(MENU_LEFT, 10);
    console::SetColor(console::Color::BrightCyan, console::Color::Black);
    std::cout << border;
    console::GotoXY(MENU_LEFT, 11);
    std::cout << "|" << centerInBox("KHOI TAO VAN MOI - NHAP TEN NGUOI CHOI (Toi da 20 ky tu)") << "|";
    console::GotoXY(MENU_LEFT, 12);
    std::cout << "|" << centerInBox("Nhan Enter de dung ten mac dinh (Player 1 / Player 2)") << "|";
    console::GotoXY(MENU_LEFT, 13);
    std::cout << border;

    console::GotoXY(MENU_LEFT + 2, 15);
    console::SetColor(console::Color::BrightRed, console::Color::Black);
    const std::string rawP1 = console::ReadLine("Nhap ten Nguoi choi 1 [X] (mac dinh 'Player 1'): ");

    console::GotoXY(MENU_LEFT + 2, 17);
    console::SetColor(console::Color::BrightBlue, console::Color::Black);
    const std::string rawP2 = console::ReadLine("Nhap ten Nguoi choi 2 [O] (mac dinh 'Player 2'): ");

    console::ResetColor();
    outPlayer1 = core::sanitizePlayerName(rawP1, "Player 1");
    outPlayer2 = core::sanitizePlayerName(rawP2, "Player 2");
}

std::string PromptLoadFilenameFromMenu() {
    const std::vector<std::string> savedFiles = storage::listSavedGames();
    // Danh sách chọn = các file .caro hiện có + [Nhap ten tep thu cong] + [Quay lai Menu]
    const int manualOptionIdx = static_cast<int>(savedFiles.size());
    const int backOptionIdx = manualOptionIdx + 1;
    const int totalOptions = backOptionIdx + 1;
    int selected = 0;

    console::ClearScreen();
    console::HideCursor();
    drawTitleBanner(1);

    auto renderList = [&]() {
        constexpr int TOP = 10;
        const std::string border = "+" + std::string(BOX_WIDTH, '-') + "+";
        console::GotoXY(MENU_LEFT, TOP);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << border;
        console::GotoXY(MENU_LEFT, TOP + 1);
        std::cout << "|";
        console::SetColor(console::Color::BrightYellow, console::Color::Black);
        std::cout << centerInBox("TAI VAN CO DA LUU (W/S chon, Enter xac nhan, Esc quay lai)");
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";
        console::GotoXY(MENU_LEFT, TOP + 2);
        std::cout << border;

        int rowY = TOP + 3;
        if (savedFiles.empty()) {
            console::GotoXY(MENU_LEFT, rowY++);
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
            console::SetColor(console::Color::Gray, console::Color::Black);
            std::cout << centerInBox("(Chua co tep .caro nao trong thu muc saves/)");
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
        }

        // Hiển thị tối đa 10 tệp gần nhất trên khung chọn để không tràn màn hình
        const int maxVisibleFiles = static_cast<int>(savedFiles.size() > 10 ? 10 : savedFiles.size());
        int startIdx = 0;
        if (selected < static_cast<int>(savedFiles.size()) && selected >= maxVisibleFiles) {
            startIdx = selected - maxVisibleFiles + 1;
        }

        for (int idx = startIdx; idx < startIdx + maxVisibleFiles; ++idx) {
            console::GotoXY(MENU_LEFT, rowY++);
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
            const std::string label = "  Tep da luu: " + savedFiles[static_cast<std::size_t>(idx)];
            if (idx == selected) {
                console::SetColor(console::Color::Black, console::Color::BrightYellow);
                std::cout << padRightInBox(" >> " + label);
            } else {
                console::SetColor(console::Color::BrightWhite, console::Color::Black);
                std::cout << padRightInBox("    " + label);
            }
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
        }

        // Mục nhập tên thủ công
        console::GotoXY(MENU_LEFT, rowY++);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";
        if (selected == manualOptionIdx) {
            console::SetColor(console::Color::Black, console::Color::BrightYellow);
            std::cout << padRightInBox(" >> [Nhap ten tep thu cong...]");
        } else {
            console::SetColor(console::Color::BrightGreen, console::Color::Black);
            std::cout << padRightInBox("    [Nhap ten tep thu cong...]");
        }
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";

        // Mục quay lại
        console::GotoXY(MENU_LEFT, rowY++);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";
        if (selected == backOptionIdx) {
            console::SetColor(console::Color::Black, console::Color::BrightYellow);
            std::cout << padRightInBox(" >> [Quay lai Menu chinh]");
        } else {
            console::SetColor(console::Color::White, console::Color::Black);
            std::cout << padRightInBox("    [Quay lai Menu chinh]");
        }
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";

        console::GotoXY(MENU_LEFT, rowY++);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << border << std::flush;
        console::ResetColor();
        return rowY;
    };

    int bottomY = renderList();
    auto redrawAll = [&]() {
        console::ClearScreen();
        drawTitleBanner(1);
        bottomY = renderList();
    };
    while (true) {
        const int key = console::ReadKeyWithResize(redrawAll);
        if (key == console::KEY_EOF || key == console::KEY_ESC) {
            return "";
        }
        if (isUpKey(key)) {
            selected = (selected + totalOptions - 1) % totalOptions;
            bottomY = renderList();
        } else if (isDownKey(key)) {
            selected = (selected + 1) % totalOptions;
            bottomY = renderList();
        } else if (key == console::KEY_ENTER) {
            if (selected == backOptionIdx) {
                return "";
            }
            if (selected == manualOptionIdx) {
                console::GotoXY(MENU_LEFT, bottomY + 1);
                console::SetColor(console::Color::BrightYellow, console::Color::Black);
                const std::string typed = console::ReadLine("Nhap ten tep can tai (vd: van1): ");
                console::ResetColor();
                return typed;
            }
            return savedFiles[static_cast<std::size_t>(selected)];
        }
    }
}

void ShowSettingsMenu(caro::rules::Settings& settings) {
    int selected = 0;
    console::ClearScreen();
    console::HideCursor();
    drawTitleBanner(1);

    auto renderSettings = [&]() {
        constexpr int TOP = 11;
        const std::string border = "+" + std::string(BOX_WIDTH, '-') + "+";
        console::GotoXY(MENU_LEFT, TOP);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << border;
        console::GotoXY(MENU_LEFT, TOP + 1);
        std::cout << "|";
        console::SetColor(console::Color::BrightYellow, console::Color::Black);
        std::cout << centerInBox("CAI DAT TRO CHOI (W/S di chuyen, Enter bat/tat, Esc quay lai)");
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << "|";
        console::GotoXY(MENU_LEFT, TOP + 2);
        std::cout << border;

        const std::string opt0 = std::string("Luat chan 2 dau (O-XXXXX-O khong thang): ") +
                                 (settings.blockBothEnds ? "[ BAT ]" : "[ TAT ]");
        const std::string opt1 = std::string("Am thanh hieu ung (Beep)               : ") +
                                 (settings.soundEnabled ? "[ BAT ]" : "[ TAT ]");
        const std::string opt2 = "Quay lai Menu chinh";
        const std::string labels[3] = {opt0, opt1, opt2};

        for (int i = 0; i < 3; ++i) {
            console::GotoXY(MENU_LEFT, TOP + 3 + i * 2);
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
            if (i == selected) {
                console::SetColor(console::Color::Black, console::Color::BrightYellow);
                std::cout << padRightInBox(" >> " + labels[i]);
            } else {
                console::SetColor(console::Color::BrightWhite, console::Color::Black);
                std::cout << padRightInBox("    " + labels[i]);
            }
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";

            if (i < 2) {
                console::GotoXY(MENU_LEFT, TOP + 4 + i * 2);
                std::cout << "|" << std::string(BOX_WIDTH, ' ') << "|";
            }
        }

        console::GotoXY(MENU_LEFT, TOP + 8);
        std::cout << border << std::flush;
        console::ResetColor();
    };

    renderSettings();
    auto redrawAll = [&]() {
        console::ClearScreen();
        drawTitleBanner(1);
        renderSettings();
    };
    while (true) {
        const int key = console::ReadKeyWithResize(redrawAll);
        if (key == console::KEY_EOF || key == console::KEY_ESC) {
            return;
        }
        if (isUpKey(key)) {
            selected = (selected + 2) % 3;
            renderSettings();
        } else if (isDownKey(key)) {
            selected = (selected + 1) % 3;
            renderSettings();
        } else if (key == console::KEY_ENTER) {
            if (selected == 0) {
                settings.blockBothEnds = !settings.blockBothEnds;
                console::Beep(660, 60, settings.soundEnabled);
                renderSettings();
            } else if (selected == 1) {
                settings.soundEnabled = !settings.soundEnabled;
                console::Beep(880, 60, settings.soundEnabled);
                renderSettings();
            } else {
                return;
            }
        }
    }
}

void ShowHelpScreen() {
    console::HideCursor();

    constexpr int TOP = 10;
    const std::string border = "+" + std::string(BOX_WIDTH, '-') + "+";
    const char* const lines[] = {
        "LUAT CHOI CO CARO (BAN CO 12 x 12):",
        " - Hai nguoi choi X va O luan phien dat quan; X luon di truoc.",
        " - Thang khi tao duoc >= 5 quan lien tiep (ngang, doc, 2 duong cheo).",
        " - Tuy chon 'Luat chan 2 dau' trong Settings (mac dinh TAT):",
        "   Neu BAT, chuoi bi quan doi phuong chan ca 2 dau se chua tinh thang.",
        " - Hoa khi toan bo 144 o tren ban co da day ma chua ben nao thang.",
        "",
        "BANG PHIM DIEU KHIEN TRONG TRAN:",
        " - W / A / S / D (hoac Phim mui ten) : Di chuyen con tro tren ban co",
        " - Enter                             : Danh quan tai o dang chon",
        " - L                                 : Luu van co vao thu muc saves/",
        " - T                                 : Tai van co tu thu muc saves/",
        " - Esc                               : Hoi luu va quay ve Menu chinh",
        "",
        "       >>> Nhan phim bat ky de quay ve Menu chinh... <<<"
    };

    const int count = static_cast<int>(sizeof(lines) / sizeof(lines[0]));

    auto drawHelp = [&]() {
        console::ClearScreen();
        drawTitleBanner(1);
        console::GotoXY(MENU_LEFT, TOP);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << border;

        for (int i = 0; i < count; ++i) {
            console::GotoXY(MENU_LEFT, TOP + 1 + i);
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
            const bool isHeading = (i == 0 || i == 7);
            const bool isFooter = (i == count - 1);
            console::SetColor(
                isHeading ? console::Color::BrightYellow
                          : (isFooter ? console::Color::BrightGreen : console::Color::White),
                console::Color::Black);
            std::cout << padRightInBox(std::string(" ") + lines[i]);
            console::SetColor(console::Color::BrightCyan, console::Color::Black);
            std::cout << "|";
        }

        console::GotoXY(MENU_LEFT, TOP + 1 + count);
        console::SetColor(console::Color::BrightCyan, console::Color::Black);
        std::cout << border << std::flush;
        console::ResetColor();
    };

    drawHelp();
    console::ReadKeyWithResize(drawHelp);
}

} // namespace caro::app
