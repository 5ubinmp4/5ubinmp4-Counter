# 5ubinmp4 Counter (`5ubinmp4.5ubinmp4counter.geode`)

Mod Geode đếm **Frame Window** phong cách **NaN GD / Antic's Counter** cho Geometry Dash (hỗ trợ **Android64, Android32, Windows, macOS, iOS**).

## Cách tự động build ra file `5ubinmp4.5ubinmp4counter.geode` ngay trên điện thoại (không cần PC)

1. Giải nén file `.zip` này ra.
2. Mở trình duyệt trên điện thoại, vào [GitHub](https://github.com) → tạo một **Repository mới** (đặt tên gì cũng được, ví dụ `5ubinmp4-counter`, chọn Public hoặc Private đều được).
3. Up toàn bộ các file/thư mục bên trong (nhớ giữ nguyên thư mục `.github/workflows/build.yml`, `src/`, `mod.json`, `CMakeLists.txt`, `about.md`, `logo.png`) lên repo đó.
4. Chuyển sang tab **Actions** trên GitHub → chọn workflow **Build 5ubinmp4 Counter** (nếu chưa tự chạy thì bấm **Run workflow**).
5. Chờ khoảng 2–5 phút để GitHub tự build xong cho cả Android64, Android32, Windows, macOS, iOS.
6. Bấm vào lượt chạy vừa xong (dấu tích xanh) → kéo xuống mục **Artifacts** → tải **`5ubinmp4.5ubinmp4counter.geode`** về máy.
7. Mở **Geode** trong Geometry Dash → **Settings** → **Install From File** → chọn file `5ubinmp4.5ubinmp4counter.geode` → khởi động lại game là xong!

## Lưu ý phiên bản Geometry Dash / Geode
- Mặc định `mod.json` đang cấu hình cho **GD 2.2091** + **Geode 6.1.0+** (bản mới nhất).
- Nếu máy bạn đang chơi GD bản cũ hơn (ví dụ `2.2074` với Geode `4.8.0` hoặc `2.2081` với Geode `5.0.0`), chỉ cần sửa dòng `"geode"` và `"gd"` trong `mod.json` cho khớp bản Geode trên máy rồi chạy lại workflow là được.

## Cách dùng trong game
- **Chế độ Live (mặc định):** Vào level là HUD tự hiện `240 FPS FP`, `120 FPS FP`, `60 FPS FP`, số `Frame` (240 TPS), `Clicks` và hiển thị độ chặt của cú bấm (`Last: 1f / 2f / ...`).
- **Chế độ Auto-Count (giống Antic's Counter / NaN GD):**
  1. Bấm Pause trong level → bấm nút **`5ubinmp4`** ở menu trái.
  2. Bấm **`Record Run`** rồi chơi/pass đoạn bạn muốn đếm frame window.
  3. Bấm Pause → mở lại bảng `5ubinmp4` → bấm **`Auto-Count`** rồi Resume. Mod sẽ tự thử dịch từng cú bấm sớm hơn/trễ hơn (`-1f, -2f...` và `+1f, +2f...`) để đo **frame window thực tế** của từng click và lưu lại.
  4. Xong xuôi mod tự chuyển sang **`Replay HUD`** để phát lại với bộ đếm frame window nhảy theo từng click kèm tiếng ding!
