#pragma once
#include "raylib.h"

// Avatar pixel 16x16 vẽ bằng code (không cần file ảnh).
// - Người chơi X: tóc đỏ dựng; người chơi O: đội mũ lưỡi trai xanh.
// - Máy: robot, đèn ăng-ten và đôi mắt đổi theo độ khó (Dễ: mắt cười, Vừa: mắt tập trung, Khó: mắt đỏ giận dữ).
namespace caro::view3d {

enum class AvatarKind { PlayerX, PlayerO, AiEasy, AiMedium, AiHard };
enum class Mood { Neutral, Happy, Sad, Thinking, Smug, Surprised };

void drawAvatar(Rectangle box, AvatarKind kind, Mood mood, float time, bool active);

} // namespace caro::view3d
