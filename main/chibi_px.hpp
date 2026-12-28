#pragma once
#include <stdint.h>
#include "board_config.h"

// Phép tính điểm ảnh dùng chung cho cảnh chibi: RGB565 "trải kênh" (G ở bit 21..26, R ở 11..15, B ở 0..4)
// để nhân/hoà cả ba kênh trong một phép tính, và bề mặt vẽ cộng màu (ánh sáng chồng lên nhau).
namespace chibi {

constexpr int W = LCD_H_RES;
constexpr int H = LCD_V_RES;
constexpr uint32_t MASK = 0x07E0F81Fu;

inline uint16_t bswap(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }
inline uint32_t expand(uint16_t c) { return (c | ((uint32_t)c << 16)) & MASK; }
inline uint16_t pack(uint32_t e) { e &= MASK; return (uint16_t)(e | (e >> 16)); }
inline uint32_t satAdd(uint32_t a, uint32_t b) {
  uint32_t t = a + b;
  if (t & 0x20u) t |= 0x1Fu;
  if (t & 0x10000u) t |= 0xF800u;
  if (t & 0x08000000u) t |= 0x07E00000u;
  return t & MASK;
}
// màu 8 bit nhân hệ số k -> dạng trải kênh
inline uint32_t ex8(const uint8_t* c, float k) {
  if (k <= 0) return 0;
  int r = (int)(c[0] * k), g = (int)(c[1] * k), b = (int)(c[2] * k);
  if (r > 255) r = 255;
  if (g > 255) g = 255;
  if (b > 255) b = 255;
  return ((uint32_t)(g >> 2) << 21) | ((uint32_t)(r >> 3) << 11) | (uint32_t)(b >> 3);
}

// sin/cos tra bảng (1024 mức): các vòng hào quang gọi hàng nghìn lần mỗi khung, sinf thật quá chậm trên ESP32
extern float SIN_LUT[1024];
void initLut();
inline float fsin(float a) { return SIN_LUT[(int)(a * 162.97466f) & 1023]; }
inline float fcos(float a) { return SIN_LUT[((int)(a * 162.97466f) + 256) & 1023]; }

struct Canvas {
  uint16_t* fb = nullptr;
  void add(int x, int y, uint32_t e) const {
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H || !e) return;
    uint16_t* p = fb + y * W + x;
    *p = bswap(pack(satAdd(expand(bswap(*p)), e)));
  }
  void line(float x0, float y0, float x1, float y1, uint32_t e) const {
    float dx = x1 - x0, dy = y1 - y0;
    float ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    int n = (int)(ax > ay ? ax : ay) + 1;
    if (n > 400) return;
    const uint32_t h = (e >> 1) & 0x03E0780Fu;          // nét dày 2 điểm ảnh: lõi sáng + viền nửa sáng
    for (int i = 0; i <= n; ++i) {
      int x = (int)(x0 + dx * i / n + 0.5f), y = (int)(y0 + dy * i / n + 0.5f);
      add(x, y, e);
      if (ax > ay) add(x, y + 1, h); else add(x + 1, y, h);
    }
  }
  void ring(float cx, float cy, float rx, float ry, uint32_t e, int n, float a0 = 0, float a1 = 6.2832f) const;
};

} // namespace chibi
