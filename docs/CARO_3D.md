# Caro 3D Edition

Bản đồ hoạ 3D của đồ án Caro, viết bằng C++17 và raylib 5.5 (OpenGL 3.3). Luật chơi, AI 3 mức, đồng hồ, loạt đấu, hoàn tác và lưu/tải không viết lại: bản 3D gọi đúng `caro::pixel::Session` mà bản Pixel 2D đang dùng, nên file trong `saves/` mở được qua lại giữa cả ba bản.

## Build và chạy

| Hệ điều hành | Lệnh | Ghi chú |
|---|---|---|
| Windows | `build_3d.cmd`, các lần sau `PLAY_CARO_3D.cmd` | Cần CMake và Visual Studio 2019+ (Desktop development with C++) hoặc MSYS2 MinGW |
| macOS | `sh build_3d.sh` hoặc bấm đúp `PLAY_CARO_3D.command` | Cần `xcode-select --install` và `brew install cmake` |
| Linux | `sh build_3d.sh`, các lần sau `sh play_caro_3d.sh` | Ubuntu/Debian: `sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` |

Script chạy `cmake -S . -B build_3d -DCARO_BUILD_3D=ON`, build, chạy CTest rồi mở game. Lần configure đầu tiên CMake tự tải mã nguồn raylib 5.5 (qua git nếu có, không thì tải file nén). Máy đã cài raylib ≥ 5.5 thì CMake dùng bản đó. Máy không có mạng: tải sẵn raylib 5.5 rồi thêm `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=<thư mục raylib>`.

Không dùng CMake: cài raylib (`brew install raylib`, MSYS2 `pacman -S mingw-w64-x86_64-raylib`) rồi `make 3d && ./caro_3d`. Test gợi ý: `make test-hints`.

Luôn chạy game từ thư mục dự án (các script đã làm vậy) để `saves/` dùng chung với bản Console/Pixel. Font tiếng Việt nằm ở `assets/3d/fonts` (DejaVu Sans, giấy phép tự do, xem `LICENSE_DejaVu.txt`) và được chép cạnh file chạy khi build.

## Tính năng

**Đồ hoạ 3D**
- Mọi hình khối và texture đều sinh bằng code (`procgen3d.cpp`), không cần file mô hình 3D. Texture độ phân giải cao, có mipmap và lọc anisotropic 16x nên vân gỗ, cát, tuyết, đá, vỏ cây, lá cây vẫn nét khi nhìn xiên.
- Bàn cờ: khung gỗ vát cạnh ghép góc 45°, lưới là rãnh khắc khử răng cưa in thẳng vào texture (không z-fighting), có 5 chấm sao (Hoshi) và toạ độ A–M / 1–13 khắc quanh viền. Bàn kê trên chân gỗ tiện tròn.
- Quân X là khối liền vát cạnh, quân O là vòng xuyến độ phân giải cao; mỗi quân có bóng tiếp xúc mềm dưới chân.
- Shader GLSL 330 tự viết (`shaders3d.hpp`): tính sáng trong không gian tuyến tính, tone mapping ACES Filmic + gamma, ánh sáng bán cầu trời/đất, sương mù theo khoảng cách.
- Bóng đổ thật: shadow map 2048×2048 từ hướng nắng/trăng, lọc PCF 5×5 cho mép bóng mềm; bàn, quân, chân bàn, cây, đá, hàng rào đều đổ bóng xuống mặt bàn và mặt đất ở cả 4 chủ đề.
- Vật liệu riêng từng loại: quân cờ bóng như sơn mài, gỗ bàn satin nhẹ, đất/cỏ/cát/tuyết/đá/vỏ cây nhám, lá cây xuyên sáng nhẹ khi ngược nắng; tuyết và rêu phủ theo hướng mặt trên của cành và đá; tuyết lấp lánh.
- Bầu trời là vòm shader: chuyển sắc theo khung giờ, mây cụm hai lớp có mặt đón sáng và mặt dưới đổ bóng, mặt trời có quầng (lens flare nhẹ ở cảnh ban ngày), trăng có miệng hố, sao nhiều cỡ và dải ngân hà.
- Trên macOS bật HiDPI (Retina): khung hình vẽ đủ độ phân giải thật, còn UI và chuột dùng toạ độ logic nên chọn ô, nút bấm vẫn khớp.
- HUD: panel nền đậm, viền sáng mảnh, chữ phụ sáng hơn để đọc rõ trên nền tuyết/biển; chú thích gợi ý có chấm màu đúng màu ô trên bàn.
- Camera quỹ đạo mượt: kéo chuột trái hoặc phải để xoay, lăn chuột để phóng to, nhìn từ trên xuống (V), đặt lại (C).
- Chọn ô bằng tia chuột giao với mặt bàn, nên bấm đúng ô ở mọi góc nhìn.

**Hiệu ứng chuyển động**
- Quân rơi xuống, xoay nhẹ, chạm bàn thì bung bụi gỗ và tia sáng, rồi nảy hai nhịp nhỏ.
- Thắng: 5 quân sáng nhấp nháy, chùm sáng vàng chạy nối 5 quân, giấy màu rơi và pháo hoa bắn quanh bàn. Máy thắng thì chỉ có tia sáng, không có pháo hoa.
- Chuyển cảnh giữa các màn hình và khi đổi chủ đề đều mờ dần qua đen.

**Chủ đề và nền sống động** (Cài đặt → Chủ đề, hoặc phím T)
- Đêm rừng: trời xanh thẫm chuyển tím lam ở chân trời, sao + ngân hà, trăng có miệng hố và quầng lạnh; địa hình nhấp nhô với đất rừng, đá phủ rêu, dương xỉ, nấm phát sáng; thông nhiều tầng cành lá kim; đom đóm ba tầng sâu; đèn lồng ấm cạnh bàn cờ.
- Bình minh: trời tím xanh xuống cam đào, mặt trời thấp cho bóng đổ dài; đồi cỏ, đá ấm màu, hoa dại; cây lá rộng mùa thu (cam, vàng mật, xanh ô-liu) xen thông; đàn chim bay hình chữ V.
- Tuyết: trời xanh lam lạnh xuống xám bạc, mây tuyết dày, bóng xanh lam nhạt; đồi tuyết trập trùng lấp lánh, tảng đá phủ tuyết, thông phủ tuyết trên từng lớp cành; hiên gỗ có hàng rào; tuyết rơi ba lớp gần/trung/xa theo gió.
- Biển: hiên gỗ trên bãi cát vàng cong thoải; nước đổi màu theo độ sâu từ xanh ngọc (thấy đáy cát + caustics) ra xanh lam đậm, bọt sóng quanh bờ và ghềnh đá; dừa thân cong có đốt, 16–18 tàu lá; hoa nhiệt đới, sao biển, trái dừa; hải âu cánh chữ M; cá heo nhảy vòng cung.
- Theo giờ máy: 5–8 giờ và 17–19 giờ là Bình minh, 8–17 giờ là Biển (tháng 12–2 là Tuyết), còn lại là Đêm rừng.
- Cây nào cũng lắc nhẹ theo gió, mây trôi liên tục.

**Phản hồi khi chơi**
- Ô dưới chuột sáng lên theo màu quân đang đi (đỏ nếu ô đã có quân), kèm bóng mờ của quân sắp đặt lơ lửng.
- Vòng vàng và mũi tên vàng nhấp nhô đánh dấu nước vừa đi.
- Gợi ý nước nguy hiểm (G để bật/tắt): đỏ = đối thủ đặt vào là thắng, phải chặn ngay (có âm báo); cam = đối thủ sẽ có 4 quân mở hai đầu; vàng = 3 quân mở; xanh lá = ô giúp bạn thắng ngay.

**Âm thanh** (toàn bộ sinh bằng code, không có file âm thanh)
- Tiếng gỗ "cộc" khi quân chạm bàn, X và O khác cao độ.
- Nhạc nền 8-bit tự soạn (Am–F–C–G, 112 BPM) phát lặp; M để bật/tắt.
- Âm thắng, thua, hoà, cảnh báo, hoàn tác, pháo hoa nổ, tiếng bấm nút.

**Nhân vật và avatar**
- Người chơi X: cậu bé tóc đỏ dựng; người chơi O: đội mũ lưỡi trai xanh. Biết chớp mắt, cười khi thắng, khóc khi thua, tròn mắt khi đối thủ sắp thắng.
- Máy là robot, mỗi mức một tính cách: Dễ (mắt xanh, luôn cười, đèn ăng-ten nháy chậm), Vừa (mắt vàng tập trung, ốc vít vàng), Khó (mắt đỏ giận dữ, sừng đỏ, đèn nháy nhanh). Khi máy nghĩ, mắt quét qua lại; máy thắng thì cười đắc ý, thua thì buồn.

## Phím tắt

| Phím | Tác dụng |
|---|---|
| Chuột trái | Đặt quân (kéo để xoay bàn) |
| Chuột phải/giữa kéo, Q/E | Xoay camera |
| Lăn chuột, +/- , PageUp/PageDown | Phóng to/thu nhỏ |
| V / C | Nhìn từ trên / đặt lại camera |
| Mũi tên, WASD + Enter/Space | Chơi bằng bàn phím (hướng theo camera) |
| U | Hoàn tác (chơi với máy thì lùi luôn nước của máy) |
| G | Bật/tắt gợi ý |
| L / O | Lưu / tải ván |
| H / B | Xin hoà / đầu hàng |
| N | Ván tiếp theo |
| T / M | Đổi chủ đề / bật tắt nhạc |
| F1, F11, Esc | Trợ giúp, toàn màn hình, tạm dừng |

Về menu hoặc thoát game đều tự lưu ván vào `saves/_autosave.caro`; menu có nút "Tiếp tục ván trước". Cửa sổ mất focus thì đồng hồ dừng và hiện màn tạm dừng.

## Cấu trúc mã (`members/06-3d-edition/`)

| File | Nội dung |
|---|---|
| `caro3d_main.cpp` | Vòng lặp ứng dụng, màn hình Menu/Thiết lập/Ván đấu, hộp thoại, HUD, chuyển cảnh, ván demo ở menu, chế độ chụp ảnh `--shot` |
| `scene3d.hpp/.cpp` | Thế giới 3D: shadow map, vật liệu, bàn cờ, quân, chỉ báo, hiệu ứng hạt, pháo hoa, lens flare, camera, chọn ô |
| `world3d.cpp` | Cảnh quan 4 chủ đề: địa hình, cây, đá, nước, sinh vật, vòm trời, đom đóm, tuyết rơi |
| `procgen3d.hpp/.cpp` | Sinh mesh (quân X vát cạnh, khung bàn, địa hình, thông, cây lá rộng, dừa, đá, cá heo...) và texture (gỗ, mặt bàn có toạ độ, cát, tuyết, cỏ, vỏ cây, lá) bằng code |
| `shaders3d.hpp` | GLSL 330: shader sáng (bóng đổ PCF, vật liệu, ACES), shader chiều sâu, vòm trời, mặt nước |
| `scene3d_detail.hpp` | Hằng số và bảng màu dựng hình dùng chung giữa các file cảnh |
| `audio3d.hpp/.cpp` | Tổng hợp âm thanh (sóng vuông/tam giác/sin/nhiễu), dựng nhạc nền thành WAV trong bộ nhớ |
| `avatar3d.hpp/.cpp` | Avatar pixel 16×16 vẽ bằng code, biểu cảm theo trạng thái |
| `threat_hints.hpp/.cpp` | Phân tích nước nguy hiểm, thuần logic, không phụ thuộc raylib |
| `qa/test_threat_hints.cpp` | 12 kiểm tra cho phần gợi ý (chạy trong CTest mặc định) |

## Kiểm thử đã làm

- Linux (Ubuntu 24.04, GCC 13, Mesa llvmpipe trên Xvfb): build sạch từ đầu bằng `-DCARO_BUILD_3D=ON` (CMake tự tải raylib 5.5), 7/7 CTest qua; build mặc định (không 3D) vẫn ra `caro` và `caro_pixel`; `make 3d` và `make test-hints` chạy được.
- Chơi thử bằng chuột và bàn phím qua xdotool: vào Thiết lập, bắt đầu ván với máy Khó, đặt quân bằng chuột và bàn phím, máy đáp trả, tạm dừng/tiếp tục, hoàn tác hai nước, lưu `saves/test1.caro`, mở danh sách tải, xoay camera, đầu hàng, về menu có tự lưu.
- Ảnh chụp trong `docs/3d_preview/` do chính game xuất ra bằng `caro_3d --shot <file> --scene menu|setup|game|hints|win|orbit --theme 0..4`.
- Bản nâng cấp đồ hoạ (3.2.0) đã chụp `--shot` đủ 4 chủ đề × menu, ván, gợi ý, thắng và góc xoay `orbit` để tự kiểm tra bầu trời, cây, địa hình, bóng đổ, bàn cờ và HUD.
- Chưa chạy thử trên máy Windows thật; mã chỉ dùng API đa nền tảng của raylib và chuẩn C++17.
