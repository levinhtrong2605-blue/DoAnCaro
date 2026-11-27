#pragma once
#include <iostream>
#include <string>

const int BoardWidth = 12;
const int BoardHeight = 12;
extern int Board[BoardWidth][BoardHeight];

int countConsecutive(int row, int col, int custom, int dr, int dc);

bool CheckWin(int row, int col, int custom);

void evaluateAfterMove(Player& player, GameState& state, int row, int col, int Turns);