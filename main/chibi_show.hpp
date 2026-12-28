#pragma once
#include <stdint.h>
#include "chibi_px.hpp"

// Chế độ trưng bày: nhân vật đứng giữa lăng kính, chuyển động nhẹ lặp lại, quanh người là hào quang ba lớp.
// Mỗi hiệu ứng bật/tắt riêng ở đây; chuyển động nhân vật (Rig/Warp) và hào quang (chibi_aura) không phụ thuộc nhau.
namespace chibi {

namespace cfg {
constexpr bool LEGS = true;          // hai chân thay nhau nhấc (cần Rig của nhân vật)
constexpr bool BOUNCE = true;        // thân nhún theo nhịp chân
constexpr bool HEAD = true;          // đầu đưa nhẹ (cần Rig)
constexpr bool BLINK = true;         // chớp mắt (cần Rig)
constexpr bool SWAY = true;          // tóc và vạt áo gợn nhẹ (cần Rig)
constexpr bool GROUND_AURA = true;   // bệ năng lượng dưới chân
constexpr bool BACK_AURA = true;     // quầng sáng và vòng xoay sau lưng
constexpr bool BODY_AURA = true;     // viền sáng quanh dáng người, dòng năng lượng, hạt quanh thân
constexpr bool SPARKLES = true;      // sao lấp lánh ngẫu nhiên
constexpr bool PARTICLES = true;     // hạt sáng riêng của cung
constexpr bool SIGN_FX = true;       // nét riêng của cung (vòng đôi Song Tử, tia dài Sư Tử, tên và sao Nhân Mã, cá Song Ngư)
constexpr float GLOW = 0.80f;        // độ sáng chung của hào quang; hạ xuống nếu lăng kính bị loá
// Màu, độ sáng, tốc độ xoay, mật độ hạt, bán kính quầng của từng cung: bảng AURA trong chibi_aura.cpp
} // namespace cfg

// Các mốc trên ảnh nhân vật (toạ độ điểm ảnh trong sprite CW x CH) để chia đầu / thân / chân và đặt mí mắt
struct Rig {
  bool    valid;
  uint8_t neckV, hipV, splitU;       // hàng cổ, hàng hông, cột chia chân trái / phải
  struct { uint8_t u, v, ru, rv; } eye[2];
  uint8_t skinU, skinV;              // điểm lấy màu da làm mí mắt
};
extern const Rig RIG[12];

// Biến dạng của một khung hình, tính từ Rig
struct Warp {
  const Rig* rig = nullptr;
  float headDx = 0, headDy = 0;      // đầu lệch (điểm ảnh nguồn)
  float liftL = 0, liftR = 0;        // bàn chân trái / phải nhấc lên
  float swayA = 0, swayPh = 0;       // biên độ và pha gợn tóc, áo
  float blink = 0;                   // 0 = mắt mở .. 1 = nhắm
  uint32_t lid = 0, lash = 0;        // màu mí và viền mi (dạng trải kênh)
};

} // namespace chibi
