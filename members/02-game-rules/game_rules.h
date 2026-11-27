#pragma once
#include <iostream>

int Turns = 0;                  // Lượt của game
const int BoardWidth = 12;      // Độ dài bàn cờ 
const int BoardHeight = 12;     // Độ cao bàn cờ 
int Board[BoardWidth][BoardHeight] = {0}; // Khởi tạo bàn cờ 12x12
int x = BoardWidth / 2;         // Vị trí x con trỏ ban đầu
int y = BoardHeight / 2;        // Vị trí y con trỏ ban đầu
bool placeMove(Player &player, int row, int col);