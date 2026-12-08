# Caro 3.0 - Pixel Edition: tai nguyen va giay phep

## Tai nguyen thuc su duoc dong goi

Ba nen Forest Dusk, Cosmic Night, Mountain Sunset duoc ve bang code C++ trong
`members/03-effects-rendering/pixel_painter.cpp`. Khong sao chep pixel tu anh ben thu ba.
Khong can tai font, engine, anh nen hay thu vien ben ngoai tren Windows. Font he thong
Segoe UI (Windows) / X11 Helvetica (Linux) duoc dung luc chay, khong phan phoi file font.

## Ba ZIP nguoi dung cung cap (da kiem tra)

- `Final.zip`: Anokolisa, *Free - Hero's Journey - Moon Graveyard*,
  https://anokolisa.itch.io/moon-graveyard . Trang tac gia liet ke `Final.zip` 427 kB.
  File `Final/Social/Autor_note.txt` cho phep dung thuong mai, credit tuy chon,
  yeu cau khong credit neu sua mau/hinh dang. Co `Background_0.png` va `Background_1.png`
  (768 x 416), grass layers, tiles, anh demo. Anh nen co mat trang va may pixel,
  cac lop canh vat nghia trang. Khong dong goi lai asset goc vi quyen phan phoi
  rieng file asset trong ZIP ma nguon chua duoc noi ro, va canh nghia trang khong
  phu hop theme mac dinh. Nguoi dung co the dung ban tai goc cua minh sau.
- `purple-alien-space-planet-game-cartoon-background.zip`: 1 EPS + 1 JPG.
  Khong tim thay file giay phep trong ZIP; khong dua vao du an.
- `cartoon-forest-landscape-endless-nature-background-computer-games-nature-tree-outdoor-plant-green-na.zip`:
  1 EPS + 1 JPG. Khong tim thay file giay phep trong ZIP; khong dua vao du an.

## Lua chon asset ben ngoai da xac minh trang

- ansimuz, *Mountain Dusk Parallax background*, CC0 1.0:
  https://ansimuz.itch.io/mountain-dusk-parallax-background .
  Mien phi tuy tam; trang liet ke 4 bien the nen. Chua tai thanh cong file ZIP.
- Da thu truy cap GitHub de lay raylib; DNS cua moi truong khong phan giai duoc github.com.
  Do do chon GDI/Win32 (Windows) va Xlib (Linux) thay raylib. Day la quyet dinh ky thuat
  cua luot 1, khong phai yeu cau giang vien. Khong can tra phi hay tai engine.

Kiem tra trang itch.io ngay 08/12/2026. Khong co asset ben thu ba duoc sao chep vao source ZIP.

Checkpoint 02: tiếp tục vẽ nền bằng mã C++ (gradient bậc, trăng, cây, cảnh xa). Không sử dụng lại dữ liệu ảnh trong ba ZIP, không kèm font; kiểm tra lại nội dung và ghi chú tác giả ngày 08/12/2026.

Checkpoint 03 (08/12/2026): kiểm tra lại cả 3 ZIP (unzip -t không lỗi). Xác minh thêm ansimuz, Parallax Forest: https://ansimuz.itch.io/parallax-forest, giấy phép CC BY 4.0 https://creativecommons.org/licenses/by/4.0/ (nếu dùng, ghi tác giả, nguồn, license và thay đổi). Mountain Dusk CC0 1.0 https://creativecommons.org/publicdomain/zero/1.0/. Curl tới trang itch.io và GitHub vẫn lỗi DNS; không tải hoặc đóng gói tài nguyên mới. Cả ba nền hiện tại tự vẽ trong C++ và không chứa hình ảnh từ ba ZIP.

Bản bàn giao 08/12/2026: kiểm tra lại 3 ZIP, tất cả `unzip -tq` đạt; trang itch.io vẫn ghi Mountain Dusk CC0 và Parallax Forest CC BY 4.0. Truy cập trang thanh toán/tải miễn phí từ container và GitHub đều báo curl (6), không phân giải DNS. Không có ảnh hay font bên thứ ba được phân phối.

QA sau bàn giao: ngày 08/12/2026, kiểm tra CRC cả ba ZIP gốc lấy lại từ Library, đều đạt. Đọc lại Autor_note.txt và trang tác giả; không có quyền phân phối riêng file gốc được nêu rõ. Hai ZIP EPS/JPG vẫn không có file license. Xác minh lại hai trang ansimuz: Mountain Dusk CC0, Parallax Forest CC BY 4.0. DNS curl vẫn lỗi 6. Không đưa thêm asset/font vào bản QA.
