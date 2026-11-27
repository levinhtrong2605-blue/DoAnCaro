#include "game_rules.h"

namespace caro::game {

    bool placeMove(Player &player, int row, int col) {
        
        if (player != Player::PlayerX) return false; // Kiểm tra xem có đang ở lượt người chơi không

        if (row < 0 || row >= BoardWidth || col < 0 || col >= BoardHeight) return false;

        
        if (Board[row][col] != Cell::Empty) return false; // Kiểm tra ô đã có quân chưa

        Board[row][col] = Cell::X;
        Turns++; 

        player = Player::PlayerO; 

        return true;
    }
}