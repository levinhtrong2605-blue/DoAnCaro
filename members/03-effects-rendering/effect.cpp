#include "effect.hpp"
#include "console_render.hpp"
#include "console.hpp"

namespace caro::ui {
void playResultEffect(const core::GameState& state,
                      const std::vector<core::Position>& line, bool soundEnabled) {
    using console::Color;
    if (!currentLayout().fits) return;
    const auto size=currentLayout().window;
    const bool isX=state.status==core::GameStatus::XWon;
    const bool won=isX || state.status==core::GameStatus::OWon;
    const auto accent=isX?Color::Red:Color::Blue;
    const std::string caption=won ? "CHUC MUNG: "+(isX?state.player1Name:state.player2Name)+" CHIEN THANG!" : "HAI BEN HOA NHAU!";
    console::Beep(won?880:523,90,soundEnabled);
    // Keep effects inside the board and status line. No fixed banner can cover the HUD.
    for(int step=0;step<6;++step) {
        if(!console::SameSize(size,console::GetWindowSize())) return;
        for(const auto& pos:line)
            drawCellStyled(pos.row,pos.col,isX?"*X*":"*O*",Color::Black,
                           step%2?Color::BrightCyan:Color::BrightYellow);
        drawPrompt(caption,2,won?accent:Color::Green);
        console::SleepMs(120);
    }
    for(const auto& pos:line)
        drawCellStyled(pos.row,pos.col,isX?"*X*":"*O*",Color::BrightWhite,accent);
}
} // namespace caro::ui
