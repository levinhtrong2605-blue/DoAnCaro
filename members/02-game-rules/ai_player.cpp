#include "ai_player.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace caro::rules {
namespace {
using namespace core;
using Clock = std::chrono::steady_clock;
constexpr int WIN = 100000000;
constexpr int DIRS[4][2] = {{0,1},{1,0},{1,1},{1,-1}};
struct Ranked { Position pos; int score; bool win; bool block; };

Cell opponent(Cell stone) { return stone == Cell::X ? Cell::O : Cell::X; }
bool emptyAt(const GameState& s, int r, int c) {
    return isValidPosition(s,r,c) && getCell(s,r,c)==Cell::Empty;
}
bool nearStone(const GameState& s, int r, int c) {
    for(int dr=-2;dr<=2;++dr) for(int dc=-2;dc<=2;++dc)
        if((dr||dc) && isValidPosition(s,r+dr,c+dc) && getCell(s,r+dr,c+dc)!=Cell::Empty) return true;
    return false;
}
int potential(const GameState& s, Position p, Cell stone) {
    // Candidate-centered contiguous runs plus five-cell windows (including gaps).
    // Scoring is heuristic only; terminal decisions always use win_checker.
    int score=0;
    constexpr int run[6][3]={{0,0,0},{0,3,8},{0,18,60},{0,110,650},{0,3000,13000},{0,20000,40000}};
    constexpr int window[6]={0,1,7,45,350,5000};
    for(const auto& d:DIRS) {
        int count=1,open=0;
        for(int sign:{-1,1}) {
            int r=p.row+sign*d[0],c=p.col+sign*d[1];
            while(isValidPosition(s,r,c) && getCell(s,r,c)==stone){++count;r+=sign*d[0];c+=sign*d[1];}
            if(emptyAt(s,r,c)) ++open;
        }
        score+=run[std::min(count,5)][open];
        for(int offset=-4;offset<=0;++offset) {
            int own=0;bool ok=true;
            for(int k=0;k<5;++k) {
                int r=p.row+(offset+k)*d[0],c=p.col+(offset+k)*d[1];
                if(!isValidPosition(s,r,c) || getCell(s,r,c)==opponent(stone)){ok=false;break;}
                if((r==p.row && c==p.col) || getCell(s,r,c)==stone) ++own;
            }
            if(ok)score+=window[own];
        }
    }
    return score;
}
std::vector<Ranked> rankMoves(GameState& s, Cell stone, const Settings& settings) {
    std::vector<Ranked> ranked;
    const bool empty=s.moveCount==0;
    for(int r=0;r<s.rows;++r) for(int c=0;c<s.cols;++c) {
        if(!emptyAt(s,r,c)) continue;
        if(!empty && !nearStone(s,r,c)) continue;
        Position p{r,c};
        // Both real win tests honor the original blocked-end and overline rules.
        s.board[r][c]=stone;
        bool win=!findWinningLine(s,p,settings).empty();
        s.board[r][c]=opponent(stone);
        bool block=!findWinningLine(s,p,settings).empty();
        s.board[r][c]=Cell::Empty;
        const int center=2*(s.rows+s.cols)-std::abs(2*r-s.rows+1)-std::abs(2*c-s.cols+1);
        const int score=potential(s,p,stone)*10+potential(s,p,opponent(stone))*9+center;
        ranked.push_back({p,score,win,block});
    }
    // Full-board fallback for arbitrary legacy boards.
    if(ranked.empty()) for(int r=0;r<s.rows;++r) for(int c=0;c<s.cols;++c)
        if(emptyAt(s,r,c)) ranked.push_back({{r,c},0,false,false});
    std::sort(ranked.begin(),ranked.end(),[](const Ranked& a,const Ranked& b){
        if(a.win!=b.win)return a.win>b.win;
        if(a.block!=b.block)return a.block>b.block;
        if(a.score!=b.score)return a.score>b.score;
        return a.pos.row!=b.pos.row?a.pos.row<b.pos.row:a.pos.col<b.pos.col;
    });
    return ranked;
}

int evaluate(const GameState& s,Cell side) {
    // Count open five-cell windows. Terminal win/lose is handled before this.
    constexpr int weights[6]={0,2,14,100,1800,18000};
    int score=0;
    for(int r=0;r<s.rows;++r) for(int c=0;c<s.cols;++c) for(const auto& d:DIRS) {
        if(!isValidPosition(s,r+4*d[0],c+4*d[1]))continue;
        int mine=0,theirs=0;
        for(int k=0;k<5;++k){
            Cell v=getCell(s,r+k*d[0],c+k*d[1]);
            mine+=v==side;theirs+=v==opponent(side);
        }
        if(!theirs)score+=weights[mine];
        if(!mine)score-=weights[theirs];
    }
    return std::max(-WIN/2,std::min(WIN/2,score));
}
struct Search {
    const Settings& rules;
    Clock::time_point deadline;
    int nodes{0};
    bool aborted{false};
    bool overBudget(){
        if(nodes>=1500 || Clock::now()>=deadline) {aborted=true;return true;}
        return false;
    }
    int negamax(GameState& s,Cell side,int depth,int ply,int alpha,int beta) {
        if(overBudget())return 0;
        ++nodes;
        if(s.moveCount==s.rows*s.cols)return 0;
        if(depth==0)return evaluate(s,side);
        auto moves=rankMoves(s,side,rules);
        if(overBudget())return 0;
        if(moves.empty())return 0;
        if(moves.front().win)return WIN-ply;
        const bool forcedBlock=moves.front().block;
        const std::size_t count=std::min<std::size_t>(8,moves.size());
        int best=-WIN;
        for(std::size_t i=0;i<count;++i){
            auto m=moves[i];
            if(forcedBlock && !m.block)break;
            auto& cell=s.board[m.pos.row][m.pos.col];cell=side;++s.moveCount;
            const int value=-negamax(s,opponent(side),depth-1,ply+1,-beta,-alpha);
            cell=Cell::Empty;--s.moveCount;
            if(aborted)return 0;
            best=std::max(best,value);alpha=std::max(alpha,value);
            if(alpha>=beta)break;
        }
        return best;
    }
};
}

core::Position chooseAiMove(const core::GameState& state,const Settings& settings,
                            std::mt19937& rng,std::chrono::milliseconds budget) {
    using namespace core;
    if(state.status!=GameStatus::Playing || state.aiDifficulty==AiDifficulty::None || !isValidGameState(state))return {-1,-1};
    GameState scratch=state;
    const auto side=playerToCell(state.currentTurn);
    const auto deadline=Clock::now()+std::max(std::chrono::milliseconds{0},budget);
    auto moves=rankMoves(scratch,side,settings);
    if(moves.empty())return {-1,-1};
    if(moves.front().win)return moves.front().pos;
    if(state.aiDifficulty==AiDifficulty::Easy) {
        // Random legal nearby moves; take a direct win, but no compulsory block.
        std::uniform_int_distribution<std::size_t> pick(0,moves.size()-1);
        return moves[pick(rng)].pos;
    }
    if(state.aiDifficulty==AiDifficulty::Medium || state.moveCount==0)return moves.front().pos;
    // Hard: iterative deepening with alpha-beta, beam ordering and a strict node/deadline budget.
    // Commit only a fully evaluated depth; when interrupted keep the previous legal move.
    Position best=moves.front().pos;
    Search search{settings,deadline};
    for(int depth=2;depth<=4;++depth){
        int alpha=-WIN;
        Position iterationBest=best;
        const bool forcedBlock=moves.front().block;
        const auto count=std::min<std::size_t>(12,moves.size());
        for(std::size_t i=0;i<count;++i){
            auto m=moves[i];
            if(forcedBlock && !m.block)break;
            auto& cell=scratch.board[m.pos.row][m.pos.col];cell=side;++scratch.moveCount;
            int score=-search.negamax(scratch,opponent(side),depth-1,1,-WIN,-alpha);
            cell=Cell::Empty;--scratch.moveCount;
            if(search.aborted)break;
            if(score>alpha){alpha=score;iterationBest=m.pos;}
        }
        if(search.aborted)break;
        best=iterationBest;
        if(alpha>=WIN-10)break;
    }
    return best;
}
} // namespace caro::rules
