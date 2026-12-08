// Caro 3D Edition: giao diện đồ hoạ 3D (raylib/OpenGL) cho cùng một lõi game với bản Console và Pixel.
// Luật chơi, AI, đồng hồ, lịch sử nước đi, lưu/tải đều dùng lại qua caro::pixel::Session.
#include "audio3d.hpp"
#include "avatar3d.hpp"
#include "scene3d.hpp"
#include "threat_hints.hpp"

#include "ai_player.hpp"
#include "game_rules.hpp"
#include "pixel_session.hpp"
#include "save_load.hpp"
#include "statistics.hpp"

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <random>
#include <string>
#include <vector>

namespace caro::view3d {
using namespace core;
namespace fs = std::filesystem;

// ------------------------------------------------------------------ cài đặt riêng của bản 3D
struct Prefs {
    int theme{4}; // 0..3 = chủ đề cố định, 4 = theo giờ máy
    bool sfx{true}, music{true}, hints{true};
};
constexpr const char* PREFS_FILE = "caro3d_settings.dat";
Prefs readPrefs() {
    std::ifstream in(PREFS_FILE);
    std::string magic;
    int version = 0, theme = 4, sfx = 1, music = 1, hints = 1;
    if (!(in >> magic >> version >> theme >> sfx >> music >> hints) || magic != "CARO_3D_SETTINGS" || version != 1 ||
        theme < 0 || theme > 4)
        return {};
    return {theme, sfx != 0, music != 0, hints != 0};
}
void writePrefs(const Prefs& p) {
    std::ofstream out(PREFS_FILE, std::ios::trunc);
    if (out) out << "CARO_3D_SETTINGS 1 " << p.theme << ' ' << p.sfx << ' ' << p.music << ' ' << p.hints << '\n';
}

// ------------------------------------------------------------------ tiện ích
std::string findAssetDir() {
    std::vector<std::string> bases{"", GetApplicationDirectory()};
    const char* rel[] = {"assets/3d", "../assets/3d", "../../assets/3d", "../Resources/assets/3d"};
    for (const auto& b : bases)
        for (const char* r : rel) {
            std::string p = b + r;
            if (FileExists((p + "/fonts/DejaVuSans.ttf").c_str())) return p;
        }
    return "assets/3d";
}
std::string timeLabel(std::int64_t ms) {
    const auto s = (std::max<std::int64_t>(0, ms) + 999) / 1000;
    char buf[32];
    std::snprintf(buf, sizeof buf, "%lld:%02lld", static_cast<long long>(s / 60), static_cast<long long>(s % 60));
    return buf;
}
std::string endLabel(EndReason r) {
    switch (r) {
    case EndReason::FiveInRow: return "Năm quân liên tiếp";
    case EndReason::BoardFull: return "Bàn cờ đã đầy";
    case EndReason::Timeout: return "Hết giờ";
    case EndReason::Resignation: return "Đầu hàng";
    case EndReason::AgreedDraw: return "Đồng ý hoà";
    default: return "Kết thúc ván";
    }
}
std::string aiName(AiDifficulty d) { return d == AiDifficulty::Easy ? "Máy (Dễ)" : d == AiDifficulty::Medium ? "Máy (Vừa)" : "Máy (Khó)"; }
void popUtf8(std::string& s) {
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
    if (!s.empty()) s.pop_back();
}
// Camera màn hình menu: thấp, nâng điểm nhìn để thấy bầu trời + cảnh quan phía sau bàn cờ.
constexpr float MENU_PITCH = 0.2f, MENU_DIST = 24.0f, MENU_LIFT = 3.6f;
Color fade(Color c, float a) { c.a = static_cast<unsigned char>(std::clamp(a, 0.0f, 1.0f) * c.a); return c; }

enum class Screen { Menu, Setup, Game };
enum class Modal { None, Pause, Settings, Help, Save, Load, Resign, Draw };

// ------------------------------------------------------------------ ứng dụng
class App {
public:
    int run(int argc, char** argv);

private:
    // tài nguyên
    Font font{}, bold{};
    bool fontsLoaded{false};
    Scene scene;
    CameraRig rig;
    Audio audio;
    Prefs prefs;
    // trạng thái
    pixel::Session session;
    pixel::Config cfg;
    int modeIdx{2}, sizeIdx{2}, timerIdx{0}, seriesIdx{0};
    bool humanIsX{true}, skipOnTimeout{false};
    Screen screen{Screen::Menu};
    Modal modal{Modal::None};
    bool running{true};
    // chuyển cảnh mờ dần
    float fadeAlpha{1.0f};
    int fadeDir{-1};
    std::function<void()> fadeAction;
    // ván demo ở menu
    GameState demo;
    float demoTimer{0.0f};
    std::mt19937 rng{static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count())};
    // ván đang chơi
    std::vector<Position> winLine;
    float winStart{-1.0f}, celebrateAt{-1.0f}, aiAt{0.0f}, clockCarry{0.0f};
    bool celebrateBig{false};
    GameStatus lastStatus{GameStatus::Playing};
    int lastMoves{-1};
    std::vector<hints::Hint> hintList;
    long long hintKey{-1};
    // nhập liệu
    Position hover{-1, -1}, cursor{-1, -1};
    bool keyboardCursor{false}, leftDown{false}, dragging{false}, overUi{false};
    Vector2 pressPos{0, 0};
    std::string hotLabel;
    int editField{-1};
    std::string input;
    bool overwriteArmed{false};
    Modal drawnModal{Modal::None}; // hộp thoại đã vẽ ở khung trước: chặn phím/nhấp chuột "lọt" sang hộp thoại vừa mở
    bool blockClicks{false};
    bool inputPristine{false}; // ký tự đầu tiên gõ vào sẽ thay tên mặc định
    std::vector<std::string> files;
    int loadPage{0};
    std::string toast;
    float toastTime{-10.0f};
    // ảnh chụp tự động (kiểm thử)
    std::string shotPath, shotScene;
    int shotFrames{0}, frameNo{0};
    float ui{1.0f};

    // vòng đời
    void loadFonts();
    void applyTheme();
    void frame();
    void update(float dt);
    void draw();
    // điều hướng
    void go(Screen s, std::function<void()> action = {});
    void startGame();
    void afterLoad(const std::string& note);
    void leaveToMenu();
    void quit();
    // logic ván
    void updateGame(float dt);
    void updateDemo(float dt);
    void onRoundEnd();
    void place(Position p);
    void undo();
    void refreshHints();
    // vẽ giao diện
    float S(float v) const { return v * ui; }
    void text(const std::string& s, float x, float y, float size, Color c, bool b = false);
    void textCenter(const std::string& s, Rectangle r, float size, Color c, bool b = false);
    Vector2 measure(const std::string& s, float size, bool b = false);
    void panel(Rectangle r, float alpha = 1.0f);
    bool button(Rectangle r, const std::string& label, bool primary = false, bool enabled = true);
    bool option(float x, float y, float w, const std::string& label, const std::string& value);
    bool textField(Rectangle r, std::string& value, int id, std::size_t maxBytes, bool fileSafe);
    void drawMenu();
    void drawSetup();
    void drawHud();
    void drawPlayerCard(Rectangle r, bool sideX);
    void drawModal();
    void drawToast();
    void showToast(const std::string& s) { toast = s; toastTime = scene.time; }
    void handleGameKeys();
    bool playing() const { return screen == Screen::Game && session.active && session.state.status == GameStatus::Playing; }
    bool humanTurn() const { return playing() && !session.aiTurn(); }
    Mood moodFor(bool sideX) const;
    void setupShot();
};

void App::loadFonts() {
    const std::string dir = findAssetDir();
    std::vector<int> cps;
    for (int c = 32; c < 127; ++c) cps.push_back(c);
    for (int c = 160; c < 0x1B1; ++c) cps.push_back(c);
    for (int c = 0x1EA0; c <= 0x1EF9; ++c) cps.push_back(c);
    for (int c = 0x2010; c <= 0x203A; ++c) cps.push_back(c); // gạch nối, ngoặc kép, "…", "‹ ›"
    for (int c : {0x2190, 0x2191, 0x2192, 0x2193, 0x25B6}) cps.push_back(c);
    const std::string reg = dir + "/fonts/DejaVuSans.ttf", bd = dir + "/fonts/DejaVuSans-Bold.ttf";
    if (FileExists(reg.c_str())) {
        // Atlas lớn + mipmap: chữ sắc nét cả ở cỡ nhỏ lẫn trên màn Retina (HiDPI nhân đôi số điểm ảnh).
        const int base = GetWindowScaleDPI().x > 1.25f ? 64 : 48;
        font = LoadFontEx(reg.c_str(), base, cps.data(), static_cast<int>(cps.size()));
        bold = FileExists(bd.c_str()) ? LoadFontEx(bd.c_str(), 64, cps.data(), static_cast<int>(cps.size())) : font;
        for (Font* f : {&font, &bold}) {
            GenTextureMipmaps(&f->texture);
            SetTextureFilter(f->texture, TEXTURE_FILTER_TRILINEAR);
        }
        fontsLoaded = true;
    } else {
        TraceLog(LOG_WARNING, "Khong tim thay font assets/3d/fonts; dung font mac dinh (khong dau).");
        font = bold = GetFontDefault();
    }
}

void App::applyTheme() {
    const ThemeId id = prefs.theme >= THEME_COUNT ? themeForClock() : static_cast<ThemeId>(prefs.theme);
    if (id != scene.themeId()) scene.setTheme(id);
}

// ------------------------------------------------------------------ văn bản & widget
Vector2 App::measure(const std::string& s, float size, bool b) { return MeasureTextEx(b ? bold : font, s.c_str(), size, size * 0.02f); }
void App::text(const std::string& s, float x, float y, float size, Color c, bool b) {
    DrawTextEx(b ? bold : font, s.c_str(), {std::round(x), std::round(y)}, size, size * 0.02f, c);
}
void App::textCenter(const std::string& s, Rectangle r, float size, Color c, bool b) {
    const Vector2 m = measure(s, size, b);
    text(s, r.x + (r.width - m.x) / 2, r.y + (r.height - m.y) / 2, size, c, b);
}
void App::panel(Rectangle r, float alpha) {
    const Theme& th = theme(scene.themeId());
    // Nền panel đậm đủ che phủ (kể cả trên nền tuyết/biển sáng), bóng đổ mềm, viền sáng mảnh + vệt sáng mép trên.
    DrawRectangleRounded({r.x + S(3), r.y + S(5), r.width, r.height}, 0.08f, 8, fade({0, 0, 0, 110}, alpha));
    DrawRectangleRounded(r, 0.08f, 8, fade(th.panel, alpha));
    DrawRectangleRoundedLinesEx(r, 0.08f, 8, std::max(1.0f, S(1.2f)), fade(th.panelEdge, alpha * 0.95f));
    DrawLineEx({r.x + S(10), r.y + S(1.5f)}, {r.x + r.width - S(10), r.y + S(1.5f)}, std::max(1.0f, S(1.0f)), fade({255, 255, 255, 60}, alpha));
}
bool App::button(Rectangle r, const std::string& label, bool primary, bool enabled) {
    const Theme& th = theme(scene.themeId());
    const Vector2 m = GetMousePosition();
    const bool hot = enabled && fadeDir == 0 && !blockClicks && shotPath.empty() && CheckCollisionPointRec(m, r); // chế độ chụp ảnh bỏ qua chuột thật
    if (CheckCollisionPointRec(m, r)) overUi = true;
    if (hot && hotLabel != label) { hotLabel = label; audio.play(Sfx::Hover); }
    const bool down = hot && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color bg = primary ? th.accent : Color{255, 255, 255, 34};
    if (hot) bg = primary ? ColorBrightness(th.accent, 0.15f) : Color{255, 255, 255, 64};
    if (!enabled) bg = {255, 255, 255, 14};
    Rectangle rr = r;
    if (down) { rr.y += S(2); }
    DrawRectangleRounded({rr.x, rr.y + S(3), rr.width, rr.height}, 0.35f, 8, {0, 0, 0, 60});
    DrawRectangleRounded(rr, 0.35f, 8, bg);
    if (hot) DrawRectangleRoundedLinesEx(rr, 0.35f, 8, S(1.5f), fade(WHITE, 0.6f));
    const Color fg = !enabled ? th.muted : primary ? Color{30, 24, 20, 255} : th.text;
    textCenter(label, rr, S(19), fg, primary);
    const bool clicked = hot && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(pressPos, r);
    if (clicked) audio.play(Sfx::Click);
    return clicked;
}
bool App::option(float x, float y, float w, const std::string& label, const std::string& value) {
    const Theme& th = theme(scene.themeId());
    text(label, x, y + S(9), S(18), th.muted);
    return button({x + w * 0.45f, y, w * 0.55f, S(38)}, "‹  " + value + "  ›");
}
bool App::textField(Rectangle r, std::string& value, int id, std::size_t maxBytes, bool fileSafe) {
    const Theme& th = theme(scene.themeId());
    const bool hot = shotPath.empty() && CheckCollisionPointRec(GetMousePosition(), r);
    if (hot) overUi = true;
    if (hot && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) editField = id;
    const bool editing = editField == id;
    bool submitted = false;
    if (editing) {
        for (int cp = GetCharPressed(); cp > 0; cp = GetCharPressed()) {
            if (cp < 32) continue;
            if (fileSafe && !((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9') || cp == '_' || cp == '-')) continue;
            if (inputPristine) { value.clear(); inputPristine = false; }
            int n = 0;
            const char* u = CodepointToUTF8(cp, &n);
            if (value.size() + n <= maxBytes) value.append(u, n);
        }
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) { inputPristine = false; popUtf8(value); }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) { submitted = true; editField = -1; }
    }
    DrawRectangleRounded(r, 0.3f, 8, editing ? Color{255, 255, 255, 60} : Color{0, 0, 0, 70});
    DrawRectangleRoundedLinesEx(r, 0.3f, 8, S(1.5f), editing ? th.accent : fade(th.panelEdge, 0.6f));
    const float size = S(19);
    const Vector2 m = measure(value, size);
    text(value, r.x + S(12), r.y + (r.height - m.y) / 2, size, editing && inputPristine && fileSafe ? th.muted : th.text);
    if (editing && std::fmod(scene.time, 1.0f) < 0.55f) DrawRectangle(static_cast<int>(r.x + S(14) + m.x), static_cast<int>(r.y + r.height * 0.22f), static_cast<int>(S(2)), static_cast<int>(r.height * 0.56f), th.text);
    return submitted;
}

// ------------------------------------------------------------------ điều hướng
void App::go(Screen s, std::function<void()> action) {
    if (fadeDir == 1) return;
    fadeDir = 1;
    fadeAction = [this, s, action]() {
        if (action) action();
        screen = s;
        modal = Modal::None;
        editField = -1;
    };
}

void App::startGame() {
    static const AiDifficulty modes[] = {AiDifficulty::None, AiDifficulty::Easy, AiDifficulty::Medium, AiDifficulty::Hard};
    static const int sizes[] = {9, 11, 13, 15};
    static const int series[] = {0, 3, 5, 7};
    cfg.ai = modes[modeIdx];
    cfg.human = humanIsX ? Player::PlayerX : Player::PlayerO;
    cfg.size = sizes[sizeIdx];
    cfg.series = series[seriesIdx];
    cfg.block = cfg.block; // giữ lựa chọn chặn hai đầu
    cfg.sound = prefs.sfx;
    cfg.timer = timerIdx == 0 ? TimerMode::None : timerIdx == 1 ? TimerMode::WholeMatch : timerIdx == 2 ? TimerMode::PerPlayer : TimerMode::PerTurn;
    cfg.seconds = timerIdx == 1 ? 300 : timerIdx == 2 ? 180 : 30;
    cfg.skip = skipOnTimeout;
    cfg.xName = sanitizePlayerName(cfg.xName, "Người chơi 1");
    cfg.oName = sanitizePlayerName(cfg.oName, "Người chơi 2");
    session.start(cfg);
    if (cfg.ai != AiDifficulty::None) {
        if (cfg.human == Player::PlayerX) session.state.player2Name = aiName(cfg.ai);
        else session.state.player1Name = aiName(cfg.ai);
    }
    afterLoad("Ván mới bắt đầu. X đi trước.");
}

void App::afterLoad(const std::string& note) {
    winLine.clear();
    winStart = celebrateAt = -1.0f;
    lastStatus = session.state.status;
    lastMoves = session.state.moveCount;
    hintKey = -1;
    hintList.clear();
    scene.syncBoard(session.state, false);
    rig.reset(std::max(session.state.rows, session.state.cols));
    cursor = session.cursor;
    aiAt = scene.time + 0.8f;
    clockCarry = 0.0f;
    if (session.state.status != GameStatus::Playing && session.state.endReason == EndReason::FiveInRow) {
        winLine = rules::findWinningLine(session.state, session.state.lastMove, session.settings());
        winStart = scene.time;
    }
    showToast(note);
}

void App::leaveToMenu() {
    if (session.active && shotPath.empty()) {
        if (session.save("_autosave", true)) showToast("Đã tự động lưu ván cờ (_autosave).");
        else showToast(session.message);
    }
    go(Screen::Menu, [this] {
        session.active = false;
        winLine.clear();
        winStart = -1.0f;
        demo = GameState{};
        demoTimer = 0.0f;
        rig.tPitch = MENU_PITCH;
        rig.tDist = MENU_DIST;
        rig.tLift = MENU_LIFT;
    });
}

void App::quit() {
    if (session.active && shotPath.empty()) session.save("_autosave", true);
    running = false;
}

// ------------------------------------------------------------------ logic ván đấu
void App::refreshHints() {
    const auto& s = session.state;
    const long long key = s.status != GameStatus::Playing ? -2 : static_cast<long long>(s.moveCount) * 4 + static_cast<int>(s.currentTurn) + (prefs.hints ? 0 : 1000000);
    if (key == hintKey) return;
    hintKey = key;
    hintList.clear();
    if (!prefs.hints || !humanTurn()) return;
    hintList = hints::analyze(s, session.settings());
    bool danger = false;
    for (const auto& h : hintList) if (h.level == hints::Level::BlockFive) danger = true;
    if (danger) { audio.play(Sfx::Warn); showToast("Cẩn thận! Đối thủ sắp có 5 quân: chặn ô màu đỏ."); }
}

void App::place(Position p) {
    if (!humanTurn() || p.row < 0) return;
    const auto res = session.move(p.row, p.col);
    if (res == rules::MoveResult::Occupied) { audio.play(Sfx::Warn, 0.8f); showToast("Ô này đã có quân."); return; }
    if (res == rules::MoveResult::Ok) { aiAt = scene.time + 0.75f; cursor = p; }
}

void App::undo() {
    if (!session.active || session.aiTurn()) return;
    if (!session.undo()) { showToast(session.message); return; }
    // Chơi với máy: hoàn tác luôn nước của máy để trả lượt lại cho người.
    if (session.aiTurn() && session.state.moveCount > 0) session.undo();
    audio.play(Sfx::Undo);
    showToast("Đã hoàn tác.");
    aiAt = scene.time + 0.8f;
}

void App::onRoundEnd() {
    const auto& s = session.state;
    winLine.clear();
    if (s.endReason == EndReason::FiveInRow) winLine = rules::findWinningLine(s, s.lastMove, session.settings());
    winStart = scene.time + 0.25f;
    celebrateAt = scene.time + 0.25f;
    toast.clear(); // thông báo cũ (vd. "Ván mới bắt đầu") không còn đúng nữa
    if (s.status == GameStatus::Draw) { audio.play(Sfx::Draw); celebrateBig = false; }
    else {
        const Player winner = s.status == GameStatus::XWon ? Player::PlayerX : Player::PlayerO;
        const bool humanLost = s.aiDifficulty != AiDifficulty::None && winner != s.humanSide;
        audio.play(humanLost ? Sfx::Lose : Sfx::Win);
        celebrateBig = !humanLost;
    }
    hintList.clear();
}

void App::updateGame(float dt) {
    auto& s = session.state;
    // Đồng hồ chỉ chạy khi đang chơi, không có hộp thoại và cửa sổ đang được chọn.
    if (playing() && modal == Modal::None && fadeDir == 0) {
        if (!IsWindowFocused() && shotPath.empty()) { modal = Modal::Pause; }
        else {
            clockCarry += dt * 1000.0f;
            const auto ms = static_cast<std::int64_t>(clockCarry);
            if (ms > 0) {
                clockCarry -= static_cast<float>(ms);
                const auto r = session.tick(ms);
                if (r == rules::TickResult::Skipped) { audio.play(Sfx::Warn); showToast("Hết giờ: bỏ lượt."); }
            }
        }
    }
    // Lượt của máy: chờ quân rơi xong và "suy nghĩ" một chút cho tự nhiên.
    if (playing() && modal == Modal::None && session.aiTurn() && fadeDir == 0 && scene.stonesSettled() && scene.time >= aiAt) {
        session.playAi(rng);
        aiAt = scene.time + 0.75f;
    }
    if (s.moveCount != lastMoves || s.status != lastStatus) {
        const bool undoHappened = s.moveCount < lastMoves;
        scene.syncBoard(s, !undoHappened);
        if (lastStatus == GameStatus::Playing && s.status != GameStatus::Playing) onRoundEnd();
        if (s.status == GameStatus::Playing && lastStatus != GameStatus::Playing) { winLine.clear(); winStart = -1; }
        lastMoves = s.moveCount;
        lastStatus = s.status;
    }
    if (celebrateAt >= 0 && scene.time >= celebrateAt) {
        scene.celebrate(winLine, celebrateBig, celebrateBig || session.state.status == GameStatus::Draw);
        celebrateAt = -1;
    }
    refreshHints();
}

void App::updateDemo(float dt) {
    demoTimer -= dt;
    if (demoTimer > 0) return;
    if (demo.board.empty() || demo.status != GameStatus::Playing) {
        if (!demo.board.empty() && demoTimer > -3.0f) return; // ngắm ván thắng thêm 3 giây
        initGame(demo, 11, 11);
        winLine.clear();
        winStart = -1.0f;
        demo.aiDifficulty = AiDifficulty::Medium;
        scene.syncBoard(demo, false);
        demoTimer = 0.8f;
        return;
    }
    demo.aiDifficulty = demo.currentTurn == Player::PlayerX ? AiDifficulty::Medium : AiDifficulty::Easy;
    demo.humanSide = getOpponent(demo.currentTurn);
    const Position p = rules::chooseAiMove(demo, {}, rng, std::chrono::milliseconds(40));
    if (p.row >= 0 && rules::placeMove(demo, p.row, p.col) == rules::MoveResult::Ok) {
        scene.syncBoard(demo, true);
        if (demo.status != GameStatus::Playing) {
            winLine = rules::findWinningLine(demo, demo.lastMove, {});
            winStart = scene.time + 0.25f;
            scene.celebrate(winLine, false);
        }
    }
    demoTimer = demo.status == GameStatus::Playing ? 0.9f : 0.0f;
    if (demo.status != GameStatus::Playing) demoTimer = -0.001f;
}

// ------------------------------------------------------------------ phím tắt trong ván
void App::handleGameKeys() {
    if (IsKeyPressed(KEY_ESCAPE)) { modal = Modal::Pause; return; }
    if (IsKeyPressed(KEY_U)) undo();
    if (IsKeyPressed(KEY_G)) { prefs.hints = !prefs.hints; writePrefs(prefs); hintKey = -1; showToast(prefs.hints ? "Gợi ý nước nguy hiểm: BẬT" : "Gợi ý nước nguy hiểm: TẮT"); }
    if (IsKeyPressed(KEY_L)) { input = "van3d"; overwriteArmed = false; editField = 1; modal = Modal::Save; }
    if (IsKeyPressed(KEY_O)) { files = storage::listSavedGames(); loadPage = 0; modal = Modal::Load; }
    if (IsKeyPressed(KEY_H) && humanTurn()) modal = Modal::Draw;
    if (IsKeyPressed(KEY_B) && humanTurn()) modal = Modal::Resign;
    if (IsKeyPressed(KEY_N) && session.active && session.state.status != GameStatus::Playing) { session.next(false); afterLoad("Ván tiếp theo."); }
    if (IsKeyPressed(KEY_C)) rig.reset(std::max(session.state.rows, session.state.cols));
    if (IsKeyPressed(KEY_V)) rig.topView();
    if (IsKeyPressed(KEY_F1)) modal = Modal::Help;
    // Di chuyển con trỏ bàn phím theo hướng nhìn của camera.
    int dr = 0, dc = 0, key = 0;
    if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressedRepeat(KEY_W)) key = 1;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressedRepeat(KEY_S)) key = 2;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressedRepeat(KEY_A)) key = 3;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressedRepeat(KEY_D)) key = 4;
    if (key) {
        const float fx = -std::sin(rig.yaw), fz = -std::cos(rig.yaw), rx = std::cos(rig.yaw), rz = -std::sin(rig.yaw);
        float vx = 0, vz = 0;
        if (key == 1) { vx = fx; vz = fz; } else if (key == 2) { vx = -fx; vz = -fz; } else if (key == 3) { vx = -rx; vz = -rz; } else { vx = rx; vz = rz; }
        if (std::fabs(vx) > std::fabs(vz)) dc = vx > 0 ? 1 : -1; else dr = vz > 0 ? 1 : -1;
        if (!keyboardCursor || cursor.row < 0) cursor = isValidPosition(session.state, session.cursor.row, session.cursor.col) ? session.cursor : Position{session.state.rows / 2, session.state.cols / 2};
        else cursor = {std::clamp(cursor.row + dr, 0, session.state.rows - 1), std::clamp(cursor.col + dc, 0, session.state.cols - 1)};
        keyboardCursor = true;
    }
    if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && cursor.row >= 0) { keyboardCursor = true; place(cursor); }
}

// ------------------------------------------------------------------ cập nhật mỗi khung hình
void App::update(float dt) {
    audio.sfxOn = prefs.sfx;
    audio.musicOn = prefs.music;
    audio.update();
    if (prefs.theme >= THEME_COUNT && static_cast<int>(scene.time) % 60 == 0) applyTheme();

    // Chuyển cảnh mờ dần.
    if (fadeDir == 1) {
        fadeAlpha += dt * 4.0f;
        if (fadeAlpha >= 1.0f) { fadeAlpha = 1.0f; if (fadeAction) { auto a = fadeAction; fadeAction = nullptr; a(); } fadeDir = -1; }
    } else if (fadeDir == -1) {
        fadeAlpha -= dt * 3.0f;
        if (fadeAlpha <= 0.0f) { fadeAlpha = 0.0f; fadeDir = 0; }
    }

    // Camera: kéo chuột (trái hoặc phải) để xoay, lăn chuột để phóng to/thu nhỏ, Q/E xoay.
    const Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { leftDown = true; dragging = false; pressPos = mouse; }
    if (leftDown && Vector2Distance(mouse, pressPos) > 7.0f && !overUi && modal == Modal::None) dragging = true;
    const Vector2 delta = GetMouseDelta();
    if (modal == Modal::None && screen == Screen::Game) {
        if ((dragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
            rig.orbit(-delta.x * 0.008f, delta.y * 0.006f);
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) rig.zoom(1.0f - wheel * 0.08f);
        if (IsKeyDown(KEY_Q)) rig.orbit(dt * 1.6f, 0);
        if (IsKeyDown(KEY_E)) rig.orbit(-dt * 1.6f, 0);
        if (IsKeyDown(KEY_PAGE_UP) || IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) rig.zoom(1.0f - dt * 1.2f);
        if (IsKeyDown(KEY_PAGE_DOWN) || IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) rig.zoom(1.0f + dt * 1.2f);
    } else if (screen != Screen::Game) {
        rig.tYaw += dt * 0.1f;
        rig.tPitch = MENU_PITCH;
        rig.tDist = MENU_DIST;
        rig.tLift = MENU_LIFT;
    }
    rig.update(dt);

    if (screen == Screen::Game && session.active) {
        updateGame(dt);
        hover = {-1, -1};
        if (modal == Modal::None && !overUi && !dragging && shotPath.empty()) scene.pick(rig.cam, mouse, hover);
        if (Vector2Length(delta) > 0.5f) keyboardCursor = false;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && leftDown && !dragging && !overUi && modal == Modal::None && fadeDir == 0) place(hover);
        if (modal == Modal::None && fadeDir == 0 && editField < 0 && shotPath.empty()) handleGameKeys();
    } else {
        updateDemo(dt);
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) { leftDown = false; dragging = false; }
    if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
    if (IsKeyPressed(KEY_M) && editField < 0 && shotPath.empty()) { prefs.music = !prefs.music; writePrefs(prefs); showToast(prefs.music ? "Nhạc nền: BẬT" : "Nhạc nền: TẮT"); }
    if (IsKeyPressed(KEY_T) && editField < 0 && modal == Modal::None && shotPath.empty()) {
        prefs.theme = (static_cast<int>(scene.themeId()) + 1) % THEME_COUNT;
        writePrefs(prefs);
        applyTheme();
        showToast(std::string("Chủ đề: ") + theme(scene.themeId()).name);
    }
    scene.update(dt, rig.cam);
}

// ------------------------------------------------------------------ vẽ
Mood App::moodFor(bool sideX) const {
    const auto& s = session.state;
    const Player me = sideX ? Player::PlayerX : Player::PlayerO;
    const bool isAi = s.aiDifficulty != AiDifficulty::None && me != s.humanSide;
    if (s.status == GameStatus::Draw) return Mood::Surprised;
    if (s.status != GameStatus::Playing) {
        const bool won = (s.status == GameStatus::XWon) == sideX;
        return won ? (isAi ? Mood::Smug : Mood::Happy) : Mood::Sad;
    }
    if (s.currentTurn == me && isAi && scene.stonesSettled()) return Mood::Thinking;
    // Đối thủ sắp thắng: tròn mắt ngạc nhiên.
    for (const auto& h : hintList) if (h.level == hints::Level::BlockFive && s.currentTurn == me) return Mood::Surprised;
    return Mood::Neutral;
}

void App::drawPlayerCard(Rectangle r, bool sideX) {
    const Theme& th = theme(scene.themeId());
    const auto& s = session.state;
    const Player me = sideX ? Player::PlayerX : Player::PlayerO;
    const bool isAi = s.aiDifficulty != AiDifficulty::None && me != s.humanSide;
    const bool active = s.status == GameStatus::Playing && s.currentTurn == me;
    AvatarKind kind = sideX ? AvatarKind::PlayerX : AvatarKind::PlayerO;
    if (isAi) kind = s.aiDifficulty == AiDifficulty::Easy ? AvatarKind::AiEasy : s.aiDifficulty == AiDifficulty::Medium ? AvatarKind::AiMedium : AvatarKind::AiHard;
    const float av = r.height - S(16);
    const bool winner = (s.status == GameStatus::XWon && sideX) || (s.status == GameStatus::OWon && !sideX);
    drawAvatar({r.x + S(8), r.y + S(8), av, av}, kind, moodFor(sideX), scene.time, active || winner || s.status == GameStatus::Draw);
    const float tx = r.x + av + S(22);
    const Color sc = stoneColor(sideX ? Cell::X : Cell::O);
    DrawRectangleRounded({tx, r.y + S(10), S(30), S(26)}, 0.4f, 6, sc);
    textCenter(sideX ? "X" : "O", {tx, r.y + S(10), S(30), S(26)}, S(18), WHITE, true);
    text(sideX ? s.player1Name : s.player2Name, tx + S(38), r.y + S(12), S(19), th.text, true);
    const int score = sideX ? s.scorePlayer1 : s.scorePlayer2;
    text("Điểm: " + std::to_string(score), tx, r.y + S(44), S(17), th.muted);
    const auto& c = s.clock;
    if (c.mode == TimerMode::PerPlayer || (c.mode == TimerMode::PerTurn && active)) {
        const std::int64_t ms = sideX ? c.xMs : c.oMs;
        const bool low = ms < 10000 && active;
        const std::string t = "⏱ " + timeLabel(ms);
        text(timeLabel(ms), tx + S(110), r.y + S(44), S(19), low && std::fmod(scene.time, 1.0f) < 0.5f ? Color{255, 90, 80, 255} : th.text, true);
        (void)t;
    }
    if (active) text(isAi ? "Đang suy nghĩ…" : "Đến lượt", tx, r.y + S(70), S(15), th.accent, true);
}

void App::drawHud() {
    const Theme& th = theme(scene.themeId());
    const auto& s = session.state;
    const float W = static_cast<float>(GetScreenWidth()), H = static_cast<float>(GetScreenHeight());

    // Thẻ người chơi.
    const Rectangle card{S(18), S(18), S(340), S(214)};
    panel(card);
    drawPlayerCard({card.x, card.y + S(4), card.width, S(102)}, true);
    DrawLineEx({card.x + S(14), card.y + S(108)}, {card.x + card.width - S(14), card.y + S(108)}, S(1), fade(th.panelEdge, 0.5f));
    drawPlayerCard({card.x, card.y + S(110), card.width, S(102)}, false);

    // Thông tin ván.
    const Rectangle info{S(18), card.y + card.height + S(12), S(340), S(122)};
    panel(info);
    std::string series = s.seriesLimit ? "Loạt BO" + std::to_string(s.seriesLimit) + " · ván " + std::to_string(stats::roundsPlayed(s) + (s.status == GameStatus::Playing ? 1 : 0)) : "Chơi tự do";
    std::string mode = s.aiDifficulty == AiDifficulty::None ? "Hai người" : aiName(s.aiDifficulty);
    text(series + "   ·   " + mode, info.x + S(16), info.y + S(14), S(17), th.text);
    text("Nước đi: " + std::to_string(s.moveCount) + "   ·   Hoà: " + std::to_string(s.scoreDraw), info.x + S(16), info.y + S(42), S(17), th.muted);
    std::string clockLine = s.clock.mode == TimerMode::None ? "Không giới hạn thời gian" : s.clock.mode == TimerMode::WholeMatch ? "Cả trận còn " + timeLabel(s.clock.sharedMs)
                          : s.clock.mode == TimerMode::PerPlayer ? "Đồng hồ riêng mỗi người" : "Mỗi lượt " + timeLabel(s.clock.limitMs) + (s.clock.skipOnTimeout ? " (bỏ lượt)" : "");
    text(clockLine, info.x + S(16), info.y + S(70), S(17), th.muted);
    text(std::string("Luật chặn hai đầu: ") + (s.blockBothEnds ? "Bật" : "Tắt") + "   ·   " + std::to_string(s.rows) + "×" + std::to_string(s.cols), info.x + S(16), info.y + S(96), S(15), th.muted);

    // Thanh lượt đi ở giữa phía trên.
    if (s.status == GameStatus::Playing) {
        const bool ai = session.aiTurn();
        const std::string who = s.currentTurn == Player::PlayerX ? s.player1Name : s.player2Name;
        std::string msg = ai ? "Máy đang suy nghĩ" + std::string(static_cast<std::size_t>(std::fmod(scene.time * 3, 4.0f)), '.') : "Lượt của " + who;
        const Vector2 m = measure(msg, S(24), true);
        Rectangle r{(W - m.x) / 2 - S(26), S(18), m.x + S(52), S(48)};
        panel(r);
        DrawCircleV({r.x + S(16), r.y + r.height / 2}, S(7), stoneColor(playerToCell(s.currentTurn)));
        text(msg, r.x + S(32), r.y + (r.height - m.y) / 2, S(24), th.text, true);
    }

    // Góc phải: chủ đề + phím camera.
    {
        const std::string t1 = std::string("Chủ đề: ") + theme(scene.themeId()).name + (prefs.theme >= THEME_COUNT ? " (theo giờ)" : "");
        const std::string t2 = "Kéo chuột: xoay · Lăn: phóng to · V: nhìn từ trên · C: đặt lại · F1: trợ giúp";
        const float w = std::max(measure(t1, S(16)).x, measure(t2, S(14)).x) + S(28);
        Rectangle r{W - w - S(18), S(18), w, S(62)};
        panel(r, 0.85f);
        text(t1, r.x + S(14), r.y + S(9), S(16), th.text, true);
        text(t2, r.x + S(14), r.y + S(36), S(14), th.muted);
    }
    if (prefs.hints && !hintList.empty()) {
        // Chú thích gợi ý: chấm màu minh hoạ đúng màu ô trên bàn cờ.
        struct Item { const char* label; Color c; };
        const Item items[] = {{"chặn ngay", {255, 50, 50, 255}}, {"chặn 4 mở", {255, 140, 30, 255}}, {"chặn 3 mở", {255, 222, 60, 255}},
                              {"nước thắng", {70, 240, 110, 255}}};
        const float fs = S(14), dot = S(5.5f), gap = S(14);
        float w = measure("Gợi ý:", fs, true).x + S(12);
        for (const auto& it : items) w += dot * 2 + S(6) + measure(it.label, fs).x + gap;
        Rectangle r{W - w - S(46), S(88), w + S(28), S(32)};
        panel(r, 0.95f);
        float x = r.x + S(14);
        const float cy = r.y + r.height / 2;
        const Vector2 lm = measure("Gợi ý:", fs, true);
        text("Gợi ý:", x, cy - lm.y / 2, fs, th.text, true);
        x += lm.x + S(12);
        for (const auto& it : items) {
            DrawCircleV({x + dot, cy}, dot + std::max(1.0f, S(1.2f)), {10, 8, 6, 200});
            DrawCircleV({x + dot, cy}, dot, it.c);
            x += dot * 2 + S(6);
            const Vector2 m = measure(it.label, fs);
            text(it.label, x, cy - m.y / 2, fs, th.text);
            x += m.x + gap;
        }
    }

    // Thanh nút phía dưới.
    struct B { const char* label; int id; bool enabled; };
    const bool human = humanTurn();
    const B btns[] = {{"Hoàn tác (U)", 0, session.active && !session.aiTurn() && s.moveCount > 0}, {prefs.hints ? "Gợi ý: Bật (G)" : "Gợi ý: Tắt (G)", 1, true},
                      {"Lưu (L)", 2, true}, {"Tải (O)", 3, true}, {"Xin hoà (H)", 4, human}, {"Đầu hàng (B)", 5, human}, {"Tạm dừng (Esc)", 6, true}};
    const float bw = S(150), bh = S(42), gap = S(10);
    const float total = 7 * bw + 6 * gap;
    float x = (W - total) / 2;
    const float y = H - bh - S(18);
    panel({x - S(12), y - S(10), total + S(24), bh + S(20)}, 0.9f);
    for (const auto& b : btns) {
        if (button({x, y, bw, bh}, b.label, false, b.enabled)) {
            switch (b.id) {
            case 0: undo(); break;
            case 1: prefs.hints = !prefs.hints; writePrefs(prefs); hintKey = -1; break;
            case 2: input = "van3d"; overwriteArmed = false; editField = 1; modal = Modal::Save; break;
            case 3: files = storage::listSavedGames(); loadPage = 0; modal = Modal::Load; break;
            case 4: modal = Modal::Draw; break;
            case 5: modal = Modal::Resign; break;
            default: modal = Modal::Pause; break;
            }
        }
        x += bw + gap;
    }

    // Kết thúc ván: dải thông báo lớn + nút.
    if (s.status != GameStatus::Playing && winStart >= 0 && scene.time >= winStart) {
        const float age = scene.time - winStart;
        const float pop = std::min(1.0f, age * 3.0f);
        const float scale = 0.6f + 0.4f * (1.0f - std::pow(1.0f - pop, 3.0f)) + 0.03f * std::sin(age * 3.0f);
        std::string title;
        if (s.status == GameStatus::Draw) title = "HOÀ!";
        else {
            const Player winner = s.status == GameStatus::XWon ? Player::PlayerX : Player::PlayerO;
            const bool humanLost = s.aiDifficulty != AiDifficulty::None && winner != s.humanSide;
            title = humanLost ? "Máy thắng rồi!" : (winner == Player::PlayerX ? s.player1Name : s.player2Name) + " thắng!";
        }
        const float ts = S(54) * scale;
        const Vector2 m = measure(title, ts, true);
        const float cy = S(96);
        Rectangle r{(W - std::max(m.x, S(520))) / 2 - S(30), cy - S(12), std::max(m.x, S(520)) + S(60), S(200)};
        panel(r, pop);
        text(title, (W - m.x) / 2 + S(3), cy + S(3), ts, fade({0, 0, 0, 160}, pop), true);
        text(title, (W - m.x) / 2, cy, ts, fade(th.accent, pop), true);
        std::string sub = endLabel(s.endReason);
        if (s.seriesLimit && stats::seriesFinished(s)) sub += "  ·  " + std::string(s.scorePlayer1 == s.scorePlayer2 ? "Hoà loạt đấu" : (s.scorePlayer1 > s.scorePlayer2 ? s.player1Name : s.player2Name) + " thắng chung cuộc!");
        const Vector2 sm = measure(sub, S(20));
        text(sub, (W - sm.x) / 2, cy + S(70), S(20), fade(th.text, pop));
        const float bw2 = S(170);
        float bx = W / 2 - (bw2 * 3 + S(20)) / 2;
        const bool seriesOver = s.seriesLimit && stats::seriesFinished(s);
        if (button({bx, cy + S(118), bw2, S(44)}, seriesOver ? "Loạt mới (N)" : "Ván tiếp (N)", true)) { session.next(false); afterLoad("Ván tiếp theo."); }
        bx += bw2 + S(10);
        if (button({bx, cy + S(118), bw2, S(44)}, "Ván tiếp, đổi bên")) { session.next(true); afterLoad("Đã đổi bên. X đi trước."); }
        bx += bw2 + S(10);
        if (button({bx, cy + S(118), bw2, S(44)}, "Về menu")) leaveToMenu();
    }
}

void App::drawMenu() {
    const Theme& th = theme(scene.themeId());
    const float H = static_cast<float>(GetScreenHeight());
    const Rectangle p{S(48), H / 2 - S(300), S(420), S(600)};
    panel(p, 0.92f);
    // Tiêu đề phát sáng.
    const float pulse = 0.5f + 0.5f * std::sin(scene.time * 2.0f);
    const std::string title = "CARO 3D";
    const Vector2 m = measure(title, S(76), true);
    const float tx = p.x + (p.width - m.x) / 2, ty = p.y + S(34);
    for (int k = 3; k >= 1; --k) text(title, tx, ty + k * S(2), S(76), fade({0, 0, 0, 255}, 0.25f), true);
    text(title, tx, ty, S(76), ColorLerp(th.accent, WHITE, pulse * 0.25f), true);
    textCenter("Năm quân liên tiếp · đồ hoạ 3D", {p.x, ty + S(88), p.width, S(26)}, S(18), th.muted);

    const bool hasAuto = storage::fileExists("_autosave");
    float y = ty + S(140);
    const float bx = p.x + S(50), bw = p.width - S(100), bh = S(50), gap = S(12);
    if (button({bx, y, bw, bh}, "Chơi mới", true)) go(Screen::Setup);
    y += bh + gap;
    if (button({bx, y, bw, bh}, "Tiếp tục ván trước", false, hasAuto))
        go(Screen::Game, [this] { if (session.load("_autosave")) afterLoad("Đã tải ván tự động lưu."); else showToast(session.message); });
    y += bh + gap;
    if (button({bx, y, bw, bh}, "Tải ván đã lưu")) { files = storage::listSavedGames(); loadPage = 0; modal = Modal::Load; }
    y += bh + gap;
    if (button({bx, y, bw, bh}, "Cài đặt")) modal = Modal::Settings;
    y += bh + gap;
    if (button({bx, y, bw, bh}, "Hướng dẫn")) modal = Modal::Help;
    y += bh + gap;
    if (button({bx, y, bw, bh}, "Thoát")) quit();
    textCenter(std::string("Chủ đề: ") + th.name + "  ·  T: đổi cảnh  ·  M: nhạc", {p.x, p.y + p.height - S(40), p.width, S(24)}, S(15), th.muted);
}

void App::drawSetup() {
    const Theme& th = theme(scene.themeId());
    const float W = static_cast<float>(GetScreenWidth()), H = static_cast<float>(GetScreenHeight());
    const Rectangle p{W / 2 - S(330), H / 2 - S(330), S(660), S(660)};
    panel(p, 0.94f);
    textCenter("THIẾT LẬP VÁN MỚI", {p.x, p.y + S(18), p.width, S(44)}, S(32), th.accent, true);
    static const char* modes[] = {"Hai người", "Máy · Dễ", "Máy · Vừa", "Máy · Khó"};
    static const char* sizes[] = {"9 × 9", "11 × 11", "13 × 13", "15 × 15"};
    static const char* timers[] = {"Tắt", "Cả trận 5 phút", "Mỗi người 3 phút", "Mỗi lượt 30 giây"};
    static const char* series[] = {"Chơi tự do", "BO3", "BO5", "BO7"};
    const float x = p.x + S(36), w = p.width - S(72);
    float y = p.y + S(80);
    const float step = S(50);
    if (option(x, y, w, "Chế độ chơi", modes[modeIdx])) modeIdx = (modeIdx + 1) % 4;
    y += step;
    if (modeIdx > 0) { if (option(x, y, w, "Bạn cầm quân", humanIsX ? "X (đi trước)" : "O (đi sau)")) humanIsX = !humanIsX; y += step; }
    const bool aiX = modeIdx > 0 && !humanIsX, aiO = modeIdx > 0 && humanIsX;
    text("Tên người chơi X", x, y + S(9), S(18), th.muted);
    bool typed = false;
    if (aiX) text("Máy", x + w * 0.45f + S(12), y + S(9), S(18), th.text); else typed |= textField({x + w * 0.45f, y, w * 0.55f, S(38)}, cfg.xName, 10, 20, false);
    y += step;
    text("Tên người chơi O", x, y + S(9), S(18), th.muted);
    if (aiO) text("Máy", x + w * 0.45f + S(12), y + S(9), S(18), th.text); else typed |= textField({x + w * 0.45f, y, w * 0.55f, S(38)}, cfg.oName, 11, 20, false);
    y += step;
    if (option(x, y, w, "Kích thước bàn", sizes[sizeIdx])) sizeIdx = (sizeIdx + 1) % 4;
    y += step;
    if (option(x, y, w, "Đồng hồ", timers[timerIdx])) timerIdx = (timerIdx + 1) % 4;
    y += step;
    if (timerIdx == 3) { if (option(x, y, w, "Khi hết giờ mỗi lượt", skipOnTimeout ? "Bỏ lượt" : "Thua ván")) skipOnTimeout = !skipOnTimeout; y += step; }
    if (option(x, y, w, "Loạt đấu", series[seriesIdx])) seriesIdx = (seriesIdx + 1) % 4;
    y += step;
    if (option(x, y, w, "Luật chặn hai đầu", cfg.block ? "Bật" : "Tắt")) cfg.block = !cfg.block;

    // Xem trước avatar.
    const float av = S(70);
    const float ay = p.y + p.height - S(150);
    drawAvatar({x, ay, av, av}, aiX ? (modeIdx == 1 ? AvatarKind::AiEasy : modeIdx == 2 ? AvatarKind::AiMedium : AvatarKind::AiHard) : AvatarKind::PlayerX, Mood::Happy, scene.time, true);
    text("vs", x + av + S(14), ay + av / 2 - S(12), S(22), th.muted, true);
    drawAvatar({x + av + S(50), ay, av, av}, aiO ? (modeIdx == 1 ? AvatarKind::AiEasy : modeIdx == 2 ? AvatarKind::AiMedium : AvatarKind::AiHard) : AvatarKind::PlayerO, Mood::Neutral, scene.time, false);
    if (modeIdx > 0) {
        static const char* blurb[] = {"", "Máy dễ: hiền, hay đi ngẫu nhiên.", "Máy vừa: biết chặn và tấn công.", "Máy khó: tìm kiếm sâu, rất khó thắng!"};
        text(blurb[modeIdx], x + 2 * av + S(70), ay + av / 2 - S(10), S(16), th.muted);
    }
    const float by = p.y + p.height - S(66);
    if (button({p.x + p.width - S(36) - S(200), by, S(200), S(46)}, "Bắt đầu  ▶", true)) go(Screen::Game, [this] { startGame(); });
    if (button({p.x + S(36), by, S(160), S(46)}, "Quay lại") || (IsKeyPressed(KEY_ESCAPE) && modal == Modal::None && editField < 0)) go(Screen::Menu);
    if (IsKeyPressed(KEY_ENTER) && !typed && editField < 0 && modal == Modal::None) go(Screen::Game, [this] { startGame(); });
}

void App::drawModal() {
    if (modal == Modal::None) { drawnModal = Modal::None; return; }
    const bool fresh = modal != drawnModal;
    drawnModal = modal;
    blockClicks = fresh;
    if (fresh) {
        while (GetCharPressed() > 0) {} // bỏ ký tự của phím tắt vừa mở hộp thoại (vd. "l")
        inputPristine = modal == Modal::Save;
    }
    const Theme& th = theme(scene.themeId());
    const float W = static_cast<float>(GetScreenWidth()), H = static_cast<float>(GetScreenHeight());
    DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), {0, 0, 0, 120});
    overUi = true;
    auto box = [&](float w, float h, const std::string& title) {
        Rectangle r{(W - S(w)) / 2, (H - S(h)) / 2, S(w), S(h)};
        panel(r);
        textCenter(title, {r.x, r.y + S(16), r.width, S(40)}, S(28), th.accent, true);
        return r;
    };
    const bool esc = IsKeyPressed(KEY_ESCAPE) && editField < 0 && !fresh;
    switch (modal) {
    case Modal::Pause: {
        Rectangle r = box(420, 440, "TẠM DỪNG");
        float y = r.y + S(80);
        const float bx = r.x + S(50), bw = r.width - S(100), bh = S(48);
        if (button({bx, y, bw, bh}, "Tiếp tục", true) || esc) modal = Modal::None;
        y += bh + S(12);
        if (button({bx, y, bw, bh}, "Lưu ván")) { input = "van3d"; overwriteArmed = false; editField = 1; modal = Modal::Save; }
        y += bh + S(12);
        if (button({bx, y, bw, bh}, "Cài đặt")) modal = Modal::Settings;
        y += bh + S(12);
        if (button({bx, y, bw, bh}, "Về menu (tự lưu)")) leaveToMenu();
        y += bh + S(12);
        if (button({bx, y, bw, bh}, "Thoát game (tự lưu)")) quit();
        break;
    }
    case Modal::Settings: {
        Rectangle r = box(560, 470, "CÀI ĐẶT");
        static const char* names[] = {"Đêm rừng", "Bình minh", "Tuyết", "Biển", "Theo giờ máy"};
        const float x = r.x + S(36), w = r.width - S(72);
        float y = r.y + S(82);
        if (option(x, y, w, "Chủ đề", names[prefs.theme])) {
            prefs.theme = (prefs.theme + 1) % 5;
            writePrefs(prefs);
            const ThemeId target = prefs.theme >= THEME_COUNT ? themeForClock() : static_cast<ThemeId>(prefs.theme);
            if (target != scene.themeId()) { fadeDir = 1; fadeAction = [this] { applyTheme(); }; }
        }
        y += S(54);
        if (option(x, y, w, "Hiệu ứng âm thanh", prefs.sfx ? "Bật" : "Tắt")) { prefs.sfx = !prefs.sfx; writePrefs(prefs); }
        y += S(54);
        if (option(x, y, w, "Nhạc nền 8-bit", prefs.music ? "Bật" : "Tắt")) { prefs.music = !prefs.music; writePrefs(prefs); }
        y += S(54);
        if (option(x, y, w, "Gợi ý nước nguy hiểm", prefs.hints ? "Bật" : "Tắt")) { prefs.hints = !prefs.hints; hintKey = -1; writePrefs(prefs); }
        y += S(54);
        if (option(x, y, w, "Toàn màn hình (F11)", IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) ? "Bật" : "Tắt")) ToggleBorderlessWindowed();
        if (!audio.ready()) text("Không mở được thiết bị âm thanh trên máy này.", x, y + S(52), S(15), th.muted);
        if (button({r.x + (r.width - S(180)) / 2, r.y + r.height - S(66), S(180), S(46)}, "Xong", true) || esc)
            modal = screen == Screen::Game && session.active ? Modal::Pause : Modal::None;
        break;
    }
    case Modal::Help: {
        Rectangle r = box(720, 560, "HƯỚNG DẪN");
        const char* lines[] = {
            "Mục tiêu: xếp 5 quân liên tiếp theo hàng ngang, dọc hoặc chéo.",
            "Chuột trái: đặt quân  ·  Kéo chuột trái/phải: xoay bàn cờ",
            "Lăn chuột hoặc +/-: phóng to, thu nhỏ  ·  Q/E: xoay  ·  V: nhìn từ trên  ·  C: đặt lại",
            "Mũi tên / WASD + Enter: chơi bằng bàn phím (theo hướng camera)",
            "U: hoàn tác  ·  G: bật/tắt gợi ý  ·  L: lưu  ·  O: tải  ·  H: xin hoà  ·  B: đầu hàng",
            "N: ván tiếp theo  ·  T: đổi chủ đề  ·  M: nhạc nền  ·  F11: toàn màn hình  ·  Esc: tạm dừng",
            "",
            "Gợi ý màu trên bàn: đỏ = đối thủ sắp thắng, phải chặn ngay;",
            "cam = đối thủ sắp có 4 quân mở hai đầu; vàng = 3 quân mở; xanh lá = ô giúp bạn thắng.",
            "Ván đang chơi tự lưu vào saves/_autosave.caro khi về menu hoặc thoát.",
            "File lưu dùng chung với bản Console và bản Pixel 2D.",
        };
        float y = r.y + S(76);
        for (const char* l : lines) { text(l, r.x + S(36), y, S(17), th.text); y += S(34); }
        if (button({r.x + (r.width - S(180)) / 2, r.y + r.height - S(66), S(180), S(46)}, "Đã hiểu", true) || esc) modal = Modal::None;
        break;
    }
    case Modal::Save: {
        Rectangle r = box(520, 300, "LƯU VÁN");
        text("Tên file (chữ, số, _ hoặc -):", r.x + S(36), r.y + S(78), S(17), th.muted);
        bool enter = textField({r.x + S(36), r.y + S(106), r.width - S(72), S(44)}, input, 1, 24, true);
        if (editField != 1 && !enter) editField = 1;
        if (overwriteArmed) text("Tên đã tồn tại: bấm Lưu lần nữa để ghi đè.", r.x + S(36), r.y + S(160), S(16), {255, 190, 90, 255});
        const bool doSave = button({r.x + r.width - S(36) - S(160), r.y + r.height - S(66), S(160), S(46)}, "Lưu", true) || enter;
        if (doSave && !input.empty()) {
            if (!overwriteArmed && storage::fileExists(input)) overwriteArmed = true;
            else {
                const bool ok = session.save(input, overwriteArmed);
                showToast(ok ? "Đã lưu: saves/" + storage::normalizeFilename(input) : session.message);
                editField = -1;
                modal = Modal::None;
            }
        }
        if (button({r.x + S(36), r.y + r.height - S(66), S(140), S(46)}, "Huỷ") || (IsKeyPressed(KEY_ESCAPE) && !fresh)) { editField = -1; modal = Modal::None; }
        break;
    }
    case Modal::Load: {
        Rectangle r = box(560, 560, "TẢI VÁN");
        const int per = 7;
        const int pages = std::max(1, (static_cast<int>(files.size()) + per - 1) / per);
        loadPage = std::clamp(loadPage, 0, pages - 1);
        float y = r.y + S(76);
        if (files.empty()) textCenter("Chưa có ván nào trong thư mục saves/.", {r.x, y + S(80), r.width, S(30)}, S(18), th.muted);
        for (int i = loadPage * per; i < std::min<int>(files.size(), (loadPage + 1) * per); ++i) {
            if (button({r.x + S(36), y, r.width - S(72), S(44)}, files[i])) {
                const std::string name = files[i];
                if (screen == Screen::Game && session.active) {
                    std::string recovery;
                    if (session.replaceFromSave(name, recovery)) afterLoad(recovery.empty() ? "Đã tải " + name : "Đã tải " + name + ". Ván cũ lưu ở " + recovery);
                    else showToast(session.message);
                    modal = Modal::None;
                } else {
                    pixel::Session probe;
                    if (probe.load(name)) go(Screen::Game, [this, name] { session.load(name); afterLoad("Đã tải " + name); });
                    else { showToast(probe.message); modal = Modal::None; }
                }
            }
            y += S(52);
        }
        const float by = r.y + r.height - S(66);
        if (pages > 1) {
            if (button({r.x + S(36), by, S(60), S(46)}, "‹", false, loadPage > 0)) --loadPage;
            textCenter(std::to_string(loadPage + 1) + " / " + std::to_string(pages), {r.x + S(100), by, S(80), S(46)}, S(17), th.muted);
            if (button({r.x + S(184), by, S(60), S(46)}, "›", false, loadPage + 1 < pages)) ++loadPage;
        }
        if (button({r.x + r.width - S(36) - S(140), by, S(140), S(46)}, "Đóng", true) || esc)
            modal = screen == Screen::Game && session.active ? Modal::None : Modal::None;
        break;
    }
    case Modal::Resign: case Modal::Draw: {
        const bool resign = modal == Modal::Resign;
        Rectangle r = box(500, 240, resign ? "ĐẦU HÀNG?" : "XIN HOÀ?");
        textCenter(resign ? "Bạn chịu thua ván này?" : "Hai bên đồng ý kết thúc ván hoà?", {r.x, r.y + S(80), r.width, S(30)}, S(19), th.text);
        if (button({r.x + r.width - S(36) - S(170), r.y + r.height - S(70), S(170), S(46)}, resign ? "Đầu hàng" : "Đồng ý hoà", true)) {
            if (resign) session.resign(); else session.draw();
            modal = Modal::None;
        }
        if (button({r.x + S(36), r.y + r.height - S(70), S(150), S(46)}, "Chơi tiếp") || esc) modal = Modal::None;
        break;
    }
    default: break;
    }
    blockClicks = false;
}

void App::drawToast() {
    const float age = scene.time - toastTime;
    if (toast.empty() || age > 3.2f) return;
    const Theme& th = theme(scene.themeId());
    const float a = std::min(1.0f, std::min(age * 6.0f, (3.2f - age) * 2.0f));
    const float W = static_cast<float>(GetScreenWidth()), H = static_cast<float>(GetScreenHeight());
    const Vector2 m = measure(toast, S(18));
    Rectangle r{(W - m.x) / 2 - S(20), H - S(140) - (1.0f - a) * S(10), m.x + S(40), S(40)};
    DrawRectangleRounded(r, 0.4f, 8, fade(th.panel, a));
    DrawRectangleRoundedLinesEx(r, 0.4f, 8, S(1.5f), fade(th.accent, a));
    text(toast, r.x + S(20), r.y + (r.height - m.y) / 2, S(18), fade(th.text, a));
}

void App::draw() {
    BeginDrawing();
    BoardView v;
    if (screen == Screen::Game && session.active) {
        v.state = &session.state;
        v.hover = keyboardCursor ? Position{-1, -1} : hover;
        v.cursor = cursor;
        v.showCursor = keyboardCursor && humanTurn();
        v.canPlace = humanTurn() && modal == Modal::None;
        v.ghost = playerToCell(session.state.currentTurn);
        v.winLine = winLine;
        v.winStart = winStart;
        v.hints = prefs.hints ? &hintList : nullptr;
        if (keyboardCursor && v.canPlace) v.hover = cursor;
    } else if (!demo.board.empty()) {
        v.state = &demo;
        if (demo.status != GameStatus::Playing) { v.winLine = winLine; v.winStart = winStart; }
    }
    scene.renderShadows(v);          // pass chiều sâu 2048x2048 cho bóng đổ
    ClearBackground(BLACK);
    scene.drawSky(GetScreenWidth(), GetScreenHeight());
    BeginMode3D(rig.cam);
    scene.draw(rig.cam, v);
    EndMode3D();
    scene.drawOverlay(rig.cam, GetScreenWidth(), GetScreenHeight());

    overUi = false;
    ui = std::clamp(std::min(GetScreenWidth() / 1280.0f, GetScreenHeight() / 800.0f), 0.72f, 1.8f);
    if (screen == Screen::Menu) drawMenu();
    else if (screen == Screen::Setup) drawSetup();
    else if (session.active) drawHud();
    if (screen == Screen::Menu && modal == Modal::None && IsKeyPressed(KEY_ESCAPE)) {} // menu: Esc không thoát nhầm
    drawModal();
    drawToast();
    if (fadeAlpha > 0.0f) DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), fade(BLACK, fadeAlpha));

    if (!shotPath.empty() && frameNo == shotFrames) {
        rlDrawRenderBatchActive();
        Image img = LoadImageFromScreen();
        ExportImage(img, shotPath.c_str());
        UnloadImage(img);
        running = false;
    }
    EndDrawing();
}

void App::frame() {
    const float dt = shotPath.empty() ? std::min(GetFrameTime(), 0.05f) : 1.0f / 60.0f;
    update(dt);
    draw();
    ++frameNo;
}

// Dựng sẵn tình huống để chụp ảnh minh hoạ / kiểm thử tự động (--shot).
void App::setupShot() {
    if (shotScene == "menu") return;
    if (shotScene == "setup") { screen = Screen::Setup; modeIdx = 3; return; }
    modeIdx = 2; humanIsX = true; sizeIdx = 2; timerIdx = 2;
    cfg.xName = "Nguyên";
    startGame();
    screen = Screen::Game;
    auto mv = [&](int r, int c) { session.move(r, c, session.aiTurn()); };
    if (shotScene == "win") {
        const int seq[][2] = {{6, 4}, {5, 5}, {6, 5}, {5, 6}, {6, 6}, {7, 7}, {6, 7}, {4, 8}, {6, 3}, {3, 3}, {6, 8}};
        for (auto& m : seq) mv(m[0], m[1]);
        aiAt = 1e9f;
    } else {
        const int seq[][2] = {{6, 6}, {5, 5}, {6, 7}, {5, 6}, {7, 6}, {5, 7}};
        for (auto& m : seq) mv(m[0], m[1]);
        aiAt = 1e9f; // giữ nguyên thế cờ để chụp
        if (shotScene == "hints") { prefs.hints = true; }
        cursor = {5, 8};
        keyboardCursor = true;
    }
    session.cursor = cursor;
    lastMoves = -1; // để updateGame đồng bộ lại và phát hiện kết thúc ván
    lastStatus = GameStatus::Playing;
    scene.syncBoard(session.state, false);
    rig.reset(13, true);
    if (shotScene == "orbit") { rig.tYaw = rig.yaw = 0.7f; rig.tPitch = rig.pitch = 0.55f; }
}

int App::run(int argc, char** argv) {
    int themeArg = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--shot" && i + 1 < argc) shotPath = argv[++i];
        else if (a == "--scene" && i + 1 < argc) shotScene = argv[++i];
        else if (a == "--theme" && i + 1 < argc) themeArg = std::atoi(argv[++i]);
        else if (a == "--frames" && i + 1 < argc) shotFrames = std::atoi(argv[++i]);
    }
    if (!shotPath.empty() && shotFrames <= 0) shotFrames = 150;
    prefs = readPrefs();
    if (themeArg >= 0 && themeArg <= 4) prefs.theme = themeArg;
    cfg.xName = "Người chơi 1";
    cfg.oName = "Người chơi 2";

    unsigned int flags = FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT;
#if defined(__APPLE__)
    // Màn Retina: framebuffer độ phân giải thật; UI + chuột vẫn dùng toạ độ logic (GetScreenWidth/GetMousePosition),
    // raylib tự nhân tỉ lệ khi vẽ nên chữ, nút và chọn ô đều khớp.
    flags |= FLAG_WINDOW_HIGHDPI;
#endif
    SetConfigFlags(flags);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 800, "Caro 3D");
    SetWindowMinSize(960, 600);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    loadFonts();
    scene.load(findAssetDir());
    applyTheme();
    if (shotPath.empty() && prefs.theme >= THEME_COUNT) applyTheme();
    if (shotPath.empty()) audio.init();
    scene.onStoneLand = [this](Cell c) { audio.play(c == Cell::X ? Sfx::PlaceX : Sfx::PlaceO, 0.95f + 0.1f * (GetRandomValue(0, 10) / 10.0f)); };
    scene.onFireworkBurst = [this] { audio.play(Sfx::Firework, 0.8f + GetRandomValue(0, 40) / 100.0f); };
    rig.reset(11, true);
    rig.tPitch = rig.pitch = MENU_PITCH;
    rig.tDist = rig.dist = MENU_DIST;
    rig.tLift = rig.lift = MENU_LIFT;
    if (!shotPath.empty()) { setupShot(); fadeAlpha = 0.0f; fadeDir = 0; }

    while (running) {
        if (WindowShouldClose()) quit();
        if (!running) break;
        frame();
    }
    audio.shutdown();
    scene.unload();
    if (fontsLoaded) { UnloadFont(font); if (bold.texture.id != font.texture.id) UnloadFont(bold); }
    CloseWindow();
    return 0;
}

} // namespace caro::view3d

int main(int argc, char** argv) {
    caro::view3d::App app;
    return app.run(argc, argv);
}
