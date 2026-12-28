# Cyber Anime — nhân vật chibi 12 cung hoàng đạo

Firmware ESP-IDF cho ESP32-S3 + màn ST7789 1,54" 240×240 đặt dưới lăng kính 30 mm. Tách ra từ dự án `Prj_Fish` (cảnh số 5).

Mười hai nhân vật chibi tự thở, đi lại, chạy, nhảy, biểu cảm, tấn công và tung chiêu nguyên tố của cung mình. Chuyển động là thủ tục: mỗi nhân vật chỉ có một ảnh tĩnh, được co giãn, nghiêng, rung, đổi sáng. Không có khung hoạt hình vẽ tay.

## Hai chế độ

**Trưng bày (mặc định).** Nhân vật đứng giữa, lơ lửng, có hào quang ba lớp: bệ năng lượng dưới chân (vòng đồng tâm, ký hiệu cung và chữ rune xoay, sóng lan, hạt bay lên), quầng sáng sau lưng (quầng mờ, ba vòng xoay, tia toả, hạt chạy trên quỹ đạo) và viền sáng quanh thân (dòng năng lượng từ chân lên đầu, hạt nhỏ quanh người), cùng sao lấp lánh và hạt sáng riêng của cung. Nhấn BOOT: nhân vật kế; để yên 60 giây thì tự đổi.

**Nhập vai.** Nhân vật tự đi lại, nhảy, biểu cảm, tấn công, tung chiêu. Nhấn 1 lần: phản ứng ngẫu nhiên; 2 lần: chiêu của cung; 3 lần: nhân vật kế.

Giữ BOOT hơn 0,8 giây để đổi chế độ.

Từng hiệu ứng của chế độ trưng bày bật/tắt bằng các hằng trong `main/chibi_show.hpp` (`cfg::LEGS`, `cfg::BLINK`, `cfg::GROUND_AURA`, `cfg::BACK_AURA`, `cfg::BODY_AURA`, …); `cfg::GLOW` chỉnh độ sáng chung của hào quang. Màu chính, màu nhấn, độ sáng, tốc độ xoay, mật độ hạt và bán kính quầng của từng cung nằm trong bảng `AURA` ở `main/chibi_aura.cpp`. Chân nhấc, đầu đưa và chớp mắt cần bảng mốc `RIG` của từng nhân vật trong `main/chibi_show.cpp`; hiện mới có Bạch Dương.

## Cấu trúc

| Tệp | Vai trò |
|---|---|
| `main/main.cpp` | khởi động, vòng vẽ 60 khung/giây, đọc nút |
| `main/chibi.cpp/.hpp` | sprite biến dạng, điều khiển nhân vật, giao diện |
| `main/chibi_anim.cpp/.hpp` | 13 trạng thái hoạt hình, tư thế, hoà trộn khi chuyển |
| `main/chibi_fx.cpp/.hpp` | hệ hạt và hình học của 12 chiêu |
| `main/chibi_show.cpp/.hpp` | chế độ trưng bày: công tắc hiệu ứng, mốc nhân vật (chân, đầu, mắt) |
| `main/chibi_aura.cpp/.hpp` | hào quang ba lớp và bảng cấu hình theo cung |
| `main/chibi_clip.cpp/.hpp` | phát đoạn hoạt hình khung-theo-khung (thay ảnh tĩnh ở chế độ trưng bày) |
| `assets/aries_idle.mp4` → `main/clip_aries.bin` | video Bạch Dương trên nền trắng và đoạn hoạt hình tạo từ nó |
| `tools/make_chibi_clip.py` | đổi video nền trắng thành đoạn hoạt hình: `python tools/make_chibi_clip.py <video> main/clip_<tên>.bin` (cần Pillow, numpy, ffmpeg hoặc gói imageio-ffmpeg) |
| `main/chibi_px.hpp` | phép tính điểm ảnh RGB565 dùng chung |
| `main/display.cpp`, `main/gfx.cpp` | trình điều khiển màn hình và thư viện vẽ |
| `main/board_config.h` | chân nối, tần số SPI, độ sáng |
| `assets/zodiac_chibi_stickers.png` | 12 nhân vật toàn thân (nguồn của sprite; nền được tách tự động) |
| `assets/zodiac_chibi_sheet.png` | tấm ảnh cũ: chỉ còn dùng dải tên cung và 6 khuôn mặt biểu cảm |
| `tools/make_chibi_art.py` | cắt hai tấm ảnh thành `main/chibi_art.bin` (cần Pillow và numpy) |
| `partitions.csv` | một vùng ứng dụng 3 MB (bộ ảnh nặng 1,6 MB) |

## Build và nạp

```
idf.py -p COM28 flash
```

Sau khi đổi tấm ảnh: `python tools/make_chibi_art.py [thư_mục_xem_trước]` rồi build lại.

## Đoạn hoạt hình từ video

Hiện đang tắt: cả 12 nhân vật dùng ảnh tĩnh đã tách nền (`main/clip_aries.bin` vẫn còn trong thư mục nhưng không nhúng vào firmware). Khi bật lại, nhân vật nào có đoạn hoạt hình thì chế độ trưng bày phát các khung của video thay cho ảnh tĩnh; bệ dưới chân và vòng sau lưng vẫn vẽ, lớp sáng quanh thân tắt. Mỗi đoạn 10 giây, 12 khung/giây chiếm khoảng 5 MB, nên firmware dùng flash 16 MB với phân vùng ứng dụng 12 MB (`partitions.csv`). Thêm nhân vật: tạo tệp bằng công cụ trên, thêm vào `EMBED_FILES` trong `main/CMakeLists.txt` và gọi `setClip(<số cung>, …)` trong `main/main.cpp`.
