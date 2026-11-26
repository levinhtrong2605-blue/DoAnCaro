#pragma once

namespace caro::app {

// Khởi chạy toàn bộ ứng dụng Caro Console (State machine: Menu -> Playing -> Result -> Playing/Menu/Exit).
int ApplicationRun();

} // namespace caro::app

using caro::app::ApplicationRun;
