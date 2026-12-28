#include "chibi_aura.hpp"
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "chibi_show.hpp"

namespace chibi {

const AuraStyle AURA[12] = {
  {{255, 60, 70},   {255, 170, 60},  1.00f, 1.10f, 1.0f, 78},   // Bạch Dương: đỏ lửa, nhấn cam
  {{70, 255, 130},  {200, 255, 120}, 0.95f, 0.80f, 1.0f, 78},   // Kim Ngưu
  {{80, 170, 255},  {220, 230, 255}, 1.00f, 1.25f, 1.0f, 78},   // Song Tử
  {{60, 160, 255},  {120, 240, 255}, 1.00f, 0.90f, 1.1f, 78},   // Cự Giải
  {{255, 170, 40},  {255, 230, 120}, 1.10f, 1.00f, 1.0f, 84},   // Sư Tử
  {{80, 255, 170},  {220, 255, 200}, 0.95f, 0.85f, 1.1f, 78},   // Xử Nữ
  {{170, 130, 255}, {255, 215, 120}, 1.00f, 0.90f, 1.0f, 78},   // Thiên Bình
  {{160, 95, 255},  {255, 90, 200},  1.00f, 1.00f, 1.0f, 76},   // Bọ Cạp
  {{255, 95, 55},   {255, 215, 120}, 1.00f, 1.15f, 0.9f, 78},   // Nhân Mã
  {{80, 220, 255},  {230, 245, 255}, 0.95f, 0.80f, 1.0f, 78},   // Ma Kết
  {{70, 170, 255},  {140, 255, 240}, 1.00f, 1.00f, 1.2f, 78},   // Bảo Bình
  {{205, 125, 255}, {120, 180, 255}, 1.00f, 0.90f, 1.1f, 80},   // Song Ngư
};

namespace {
constexpr int MAXPX = 160 * 200;
// Bản đồ viền sáng của nhân vật đang hiện + bộ đệm làm mờ. Cấp phát ở lần dùng đầu (sau khi hai bộ đệm khung đã có chỗ),
// không để tĩnh: RAM tĩnh lớn làm vùng heap liền mạch không còn đủ cho bộ đệm khung thứ hai.
uint8_t *g_glow = nullptr, *g_tmp = nullptr;
bool bufs() {
  if (!g_glow) g_glow = (uint8_t*)malloc(MAXPX);
  if (!g_tmp) g_tmp = (uint8_t*)malloc(MAXPX);
  return g_glow && g_tmp;
}
const uint8_t WHITE[3] = {240, 245, 255};
const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
constexpr float SQ = 0.20f;                       // độ dẹt của bệ dưới chân (nhìn chếch từ trên)
constexpr float BACK_UP = 104.0f;                 // tâm quầng sau lưng cao hơn chân bấy nhiêu

inline float frac(float v) { v += 4096.0f; return v - (int)v; }      // nhanh hơn floorf; đủ cho |v| < 4096
inline float hashf(int i) { uint32_t h = (uint32_t)i * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (h & 0xFFFF) / 65535.0f; }

void boxBlur(const uint8_t* src, uint8_t* dst, int n, int stride, int r) {       // một hàng hoặc một cột
  int sum = 0;
  for (int i = 0; i <= r && i < n; ++i) sum += src[i * stride];
  for (int i = 0; i < n; ++i) {
    dst[i * stride] = (uint8_t)(sum / (2 * r + 1));
    if (i + r + 1 < n) sum += src[(i + r + 1) * stride];
    if (i - r >= 0) sum -= src[(i - r) * stride];
  }
}

// cung tròn (hoặc elip dẹt q) có nét đứt: dash đoạn, on = phần sáng của mỗi đoạn
void arc(const Canvas& cv, float cx, float cy, float r, float q, float phase, int dash, float on, const uint8_t* col, float k) {
  if (k <= 0.01f) return;
  int n = (int)(r * (q < 0.5f ? 3.4f : 5.2f));
  uint32_t e = ex8(col, k), h = ex8(col, k * 0.4f);
  for (int i = 0; i < n; ++i) {
    float a = 6.2832f * i / n;
    if (dash && frac((a + phase) * dash * (1.0f / 6.2832f)) > on) continue;
    int x = (int)(cx + r * fcos(a) + 0.5f), y = (int)(cy + r * q * fsin(a) + 0.5f);
    cv.add(x, y, e);
    cv.add(x, y + 1, h);
  }
}
} // namespace

float Aura::rnd() {
  seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
  return (seed_ & 0xFFFFFF) / 16777215.0f;
}

void Aura::prepare(int sign, const uint16_t* chr, int cw, int ch, const uint16_t* title, int tw, int th) {
  sign_ = sign; cw_ = cw; ch_ = ch; title_ = title; tw_ = tw; th_ = th;
  for (P& p : p_) p.life = 0;
  if (cw * ch <= MAXPX && bufs()) {
    // Dáng người đặc: điểm đen thông ra mép ảnh là "bên ngoài", điểm đen bị vây kín (áo quần tối) tính là thân.
    // Sau đó làm mờ hai lượt và chỉ giữ phần toả ra ngoài mép, để viền sáng không phủ lên nhân vật.
    uint8_t* out = g_tmp;
    for (int y = 0; y < ch; ++y)
      for (int x = 0; x < cw; ++x) out[y * cw + x] = !chr[y * cw + x] && (x == 0 || y == 0 || x == cw - 1 || y == ch - 1);
    for (int pass = 0; pass < 4; ++pass) {
      for (int y = 1; y < ch - 1; ++y)
        for (int x = 1; x < cw - 1; ++x) { int i = y * cw + x; if (!chr[i] && !out[i] && (out[i - 1] || out[i - cw])) out[i] = 1; }
      for (int y = ch - 2; y > 0; --y)
        for (int x = cw - 2; x > 0; --x) { int i = y * cw + x; if (!chr[i] && !out[i] && (out[i + 1] || out[i + cw])) out[i] = 1; }
    }
    for (int i = 0; i < cw * ch; ++i) g_glow[i] = out[i] ? 0 : 255;
    for (int pass = 0; pass < 2; ++pass) {
      for (int y = 0; y < ch; ++y) boxBlur(g_glow + y * cw, g_tmp + y * cw, cw, 1, 5);
      for (int x = 0; x < cw; ++x) boxBlur(g_tmp + x, g_glow + x, ch, cw, 5);
    }
    for (int i = 0; i < cw * ch; ++i) { int b = g_glow[i]; g_glow[i] = (uint8_t)(b < 128 ? 2 * b : 0); }
  }
  // ký hiệu cung = cụm cột sáng đầu tiên của dải tên, kết thúc ở khoảng trống đầu tiên rộng >= 3 cột
  ga_ = -1; gb_ = 0;
  int gap = 0;
  for (int x = 0; x < tw; ++x) {
    bool lit = false;
    for (int y = 0; y < th && !lit; ++y) { uint16_t v = bswap(title[y * tw + x]); lit = ((v >> 5) & 63) > 26 || (v >> 11) > 13 || (v & 31) > 13; }
    if (lit) { if (ga_ < 0) ga_ = x; gb_ = x; gap = 0; }
    else if (ga_ >= 0 && ++gap >= 3) break;
  }
  if (ga_ < 0) ga_ = 0;
}

void Aura::update(float dt, const AuraPose& p) {
  const AuraStyle& st = AURA[sign_];
  for (P& q : p_) {
    if (q.life <= 0) continue;
    q.life -= dt;
    q.x += (q.vx + 7.0f * fsin(q.ph + q.life * 3.0f)) * dt; q.y += q.vy * dt;
  }
  auto spawn = [&](uint8_t kind) -> P* {
    for (P& q : p_) if (q.life <= 0) { q.kind = kind; q.c2 = rnd() < 0.35f; q.ph = rnd() * 6.28f; return &q; }
    return nullptr;
  };
  if (cfg::GROUND_AURA) {                          // hạt bay lên từ bệ
    accG_ += 9.0f * st.density * dt;
    while (accG_ >= 1.0f) {
      accG_ -= 1.0f;
      if (P* q = spawn(0)) {
        float a = rnd() * 6.2832f, r = 20.0f + 62.0f * rnd();
        q->x = p.cx + r * fcos(a); q->y = p.feetY + r * SQ * fsin(a);
        q->vx = 0; q->vy = -(16.0f + 30.0f * rnd()); q->life = 1.2f + 1.4f * rnd(); q->inv = 1.0f / q->life;
      }
    }
  }
  if (cfg::BODY_AURA && body_ && cw_ * ch_ <= MAXPX && g_glow) {      // hạt nhỏ sinh ở mép dáng người (vai, tay, thân), trôi ra ngoài và lên trên
    accB_ += 7.0f * st.density * dt;
    while (accB_ >= 1.0f) {
      accB_ -= 1.0f;
      for (int tries = 0; tries < 6; ++tries) {
        int u = (int)(rnd() * (cw_ - 1)), v = (int)(rnd() * (ch_ - 1));
        if (g_glow[v * cw_ + u] < 170) continue;
        if (P* q = spawn(1)) {
          q->x = p.ax + (u - cw_ * 0.5f) * p.scale; q->y = p.ay - (ch_ - v) * p.scale;
          q->vx = (u < cw_ / 2 ? -1.0f : 1.0f) * (3.0f + 9.0f * rnd()); q->vy = -(8.0f + 16.0f * rnd());
          q->life = 0.8f + 0.9f * rnd(); q->inv = 1.0f / q->life;
        }
        break;
      }
    }
  }
  if (cfg::SPARKLES) {
    for (Spark& s : s_) if (s.life > 0) s.life -= dt;
    if ((nextS_ -= dt) <= 0) {
      nextS_ = 0.14f + 0.3f * rnd();
      for (Spark& s : s_) if (s.life <= 0) {
        float a = rnd() * 6.2832f, r = 64.0f + 40.0f * rnd();
        s.x = p.cx + r * fcos(a); s.y = p.feetY - BACK_UP + r * 0.9f * fsin(a);
        if (s.x < 10 || s.x > W - 11 || s.y < 34 || s.y > H - 12) break;
        s.life = 0.45f + 0.7f * rnd(); s.inv = 1.0f / s.life; s.size = (uint8_t)(2 + (int)(rnd() * 2.99f));
        break;
      }
    }
  }
}

// ký hiệu cung lấy từ dải tên, thu nhỏ và ép dẹt cho nằm trên mặt bệ
void Aura::glyph(const Canvas& cv, float x, float y, float k) const {
  const float sxs = 0.72f, sys = 0.40f;
  int gw = gb_ - ga_ + 1, dw = (int)(gw * sxs), dh = (int)(th_ * sys);
  const AuraStyle& st = AURA[sign_];
  for (int j = 0; j < dh; ++j)
    for (int i = 0; i < dw; ++i) {
      uint16_t v = bswap(title_[(int)(j / sys) * tw_ + ga_ + (int)(i / sxs)]);
      int lum = ((v >> 5) & 63) * 4;
      int r = (v >> 11) * 8, b = (v & 31) * 8;
      if (r > lum) lum = r;
      if (b > lum) lum = b;
      if (lum < 90) continue;
      cv.add((int)x - dw / 2 + i, (int)y - dh / 2 + j, ex8(st.c2, k * lum * (1.0f / 255.0f)));
    }
}

void Aura::drawBack(uint16_t* fb, const AuraPose& p, float t, float vis, int part) const {
  Canvas cv{fb};
  const AuraStyle& st = AURA[sign_];
  const float g = cfg::GLOW * st.intensity * vis, sp = st.speed;
  const float pulse = 0.5f + 0.5f * fsin(t * 1.7f);
  const float bx = p.cx, by = p.feetY - BACK_UP;

  if (cfg::BACK_AURA && (part < 0 || part == 2)) {
    // quầng sáng mềm: ghi thẳng lên nền đen (chưa có gì bên dưới), rung điểm ảnh để không lộ vân tròn
    uint16_t lut[64];
    const float peak = 0.42f * g * (0.85f + 0.15f * pulse);
    for (int i = 0; i < 64; ++i) { float f = 1.0f - i / 63.0f; lut[i] = bswap(pack(ex8(st.c1, peak * f * (0.4f + 0.6f * f)))); }
    int R = (int)st.glowR, R2 = R * R, cxi = (int)bx, cyi = (int)by;
    const uint32_t inv = (1008u << 14) / (uint32_t)R2;          // thay phép chia mỗi điểm ảnh bằng phép nhân
    for (int y = cyi - R; y <= cyi + R; ++y) {
      if ((unsigned)y >= (unsigned)H) continue;
      int dy = y - cyi, w = (int)sqrtf((float)(R2 - dy * dy));
      int xa = cxi - w < 0 ? 0 : cxi - w, xb = cxi + w > W - 1 ? W - 1 : cxi + w;
      uint16_t* d = fb + y * W + xa;
      for (int x = xa; x <= xb; ++x, ++d) {
        int dx = x - cxi, idx = (int)((((uint32_t)(dx * dx + dy * dy) * inv) >> 14) + BAYER[y & 3][x & 3]) >> 4;
        *d = lut[idx > 63 ? 63 : idx];
      }
    }
  }
  if (cfg::BACK_AURA && (part < 0 || part == 0)) {
    // ba vòng đồng tâm: bán kính, chiều xoay, tốc độ, kiểu nét và độ rõ khác nhau; cả cụm co giãn nhẹ
    const float sc = 1.0f + 0.02f * fsin(t * 1.3f);
    arc(cv, bx, by, 56.0f * sc, 1, t * 0.55f * sp, 8, 0.78f, st.c1, g * (0.70f + 0.20f * pulse));
    arc(cv, bx, by, 72.0f * sc, 1, -t * 0.38f * sp, 24, 0.55f, st.c2, g * 0.50f);
    arc(cv, bx, by, 88.0f * sc, 1, 0, 0, 1, st.c1, g * (0.34f + 0.12f * pulse));
    arc(cv, bx, by, 91.0f * sc, 1, t * 0.22f * sp, 6, 0.86f, st.c1, g * 0.40f);
    for (int i = 0; i < 24; ++i) {                             // vạch khắc trên vòng giữa
      float a = i * (6.2832f / 24) - t * 0.38f * sp, r0 = 72.0f * sc, r1 = r0 + (i % 3 ? 3.0f : 6.0f);
      cv.line(bx + r0 * fcos(a), by + r0 * fsin(a), bx + r1 * fcos(a), by + r1 * fsin(a), ex8(st.c2, g * 0.40f));
    }
    const bool leo = sign_ == 4;                                // tia toả; Sư Tử có tia dài như mặt trời
    for (int i = 0; i < 18; ++i) {
      float a = i * (6.2832f / 18) + t * 0.16f * sp, w = 0.5f + 0.5f * fsin(t * 2.2f + i * 2.4f);
      float r0 = 94.0f, r1 = r0 + ((i & 1) ? 5.0f : 10.0f) * (0.5f + 0.5f * w) * (leo ? 1.5f : 1.0f);
      cv.line(bx + r0 * fcos(a), by + r0 * fsin(a), bx + r1 * fcos(a), by + r1 * fsin(a), ex8(i & 1 ? st.c1 : st.c2, g * (0.30f + 0.35f * w)));
    }
    for (int i = 0; i < 5; ++i) {                              // hạt sáng chạy trên quỹ đạo, kéo đuôi
      float r = (i & 1 ? 72.0f : 88.0f) * sc, w0 = (i & 1 ? -0.9f : 0.6f) * sp;
      for (int j = 0; j < 12; ++j) {
        float a = t * w0 + i * 1.2566f - (w0 > 0 ? 1 : -1) * j * 0.03f, f = 1.0f - j / 12.0f;
        int x = (int)(bx + r * fcos(a) + 0.5f), y = (int)(by + r * fsin(a) + 0.5f);
        uint32_t e = ex8(j < 2 ? WHITE : st.c2, g * f);
        cv.add(x, y, e);
        if (j < 3) { cv.add(x + 1, y, e); cv.add(x, y + 1, e); }
      }
    }
    if (cfg::SIGN_FX && sign_ == 2)                             // Song Tử: thêm hai vòng elip bắt chéo, xoay ngược nhau
      for (int k = 0; k < 2; ++k) {
        float roll = k ? 0.7f : -0.7f, cr = fcos(roll), sr = fsin(roll);
        for (int i = 0; i < 330; ++i) {
          float a = 6.2832f * i / 330;
          if (frac((a + (k ? t : -t) * 1.2f) * (8.0f / 6.2832f)) > 0.6f) continue;
          float ex = 98.0f * fcos(a), ey = 30.0f * fsin(a);
          cv.add((int)(bx + ex * cr - ey * sr + 0.5f), (int)(by + ex * sr + ey * cr + 0.5f), ex8(k ? st.c1 : st.c2, g * 0.6f));
        }
      }
  }

  if (part >= 0 && part != 1) return;
  if (cfg::GROUND_AURA) {
    const float gx = p.cx, gy = p.feetY;
    for (int i = 0; i < 2; ++i) {                              // sóng năng lượng lan ra từ tâm bệ
      float u = frac(t * 0.42f + i * 0.5f), r = 18.0f + 74.0f * u;
      arc(cv, gx, gy, r, SQ, 0, 0, 1, st.c1, g * 0.6f * (1.0f - u) * (1.0f - u) * (u < 0.12f ? u * 8.3f : 1.0f));
    }
    // ba vòng: trong xoay thuận, giữa xoay ngược, ngoài xoay thuận chậm
    arc(cv, gx, gy, 44.0f, SQ, t * 1.0f * sp, 10, 0.7f, st.c2, g * (0.55f + 0.25f * pulse));
    arc(cv, gx, gy, 62.0f, SQ, -t * 0.6f * sp, 3, 0.9f, st.c1, g * 0.75f);
    arc(cv, gx, gy, 86.0f, SQ, t * 0.3f * sp, 30, 0.5f, st.c1, g * (0.60f - 0.20f * pulse));
    arc(cv, gx, gy, 89.0f, SQ, 0, 0, 1, st.c1, g * 0.30f);
    for (int i = 0; i < 12; ++i) {                             // vạch toả giữa vòng trong và vòng giữa, sáng đuổi nhau
      float a = i * 0.5236f - t * 0.6f * sp, w = frac(t * 0.9f - i / 12.0f);
      cv.line(gx + 47.0f * fcos(a), gy + 47.0f * SQ * fsin(a), gx + 59.0f * fcos(a), gy + 59.0f * SQ * fsin(a), ex8(st.c1, g * (0.25f + 0.6f * (1.0f - w) * (1.0f - w))));
    }
    // trên dải giữa vòng giữa và vòng ngoài: 3 ký hiệu cung xen 6 chữ rune, cùng xoay chậm
    for (int i = 0; i < 9; ++i) {
      float a = i * (6.2832f / 9) + t * 0.45f * sp, s = fsin(a);
      float x = gx + 74.0f * fcos(a), y = gy + 74.0f * SQ * s;
      float k = g * (0.45f + 0.35f * (s > 0 ? s : 0.3f * -s) + 0.2f * fsin(t * 2.6f + i * 1.9f));   // phía gần người xem rõ hơn
      if (i % 3 == 0) glyph(cv, x, y, k * 1.25f);
      else {                                                    // rune: vài nét ngắn chọn theo số thứ tự
        uint32_t e = ex8(st.c2, k * 0.8f);
        int h = (int)(hashf(i + sign_ * 16) * 255.0f);
        cv.line(x - 3, y - 2, x - 3, y + 2, e);
        if (h & 1) cv.line(x - 3, y - 2, x + 2, y - 2, e); else cv.line(x - 3, y, x + 2, y + 2, e);
        if (h & 2) cv.line(x + 2, y - 2, x + 2, y + 2, e); else cv.line(x - 3, y + 2, x + 3, y - 1, e);
        if (h & 4) cv.add((int)x, (int)y, e);
      }
    }
  }
  // hạt bay lên từ bệ: vẽ ở lớp sau
  for (const P& q : p_) {
    if (q.life <= 0 || q.kind != 0) continue;
    float f = q.life * q.inv; f = f > 0.8f ? (1.0f - f) * 5.0f : f * 1.25f;
    uint32_t e = ex8(q.c2 ? st.c2 : st.c1, g * f);
    int x = (int)q.x, y = (int)q.y;
    cv.add(x, y, e); cv.add(x, y - 1, ex8(st.c1, g * f * 0.5f)); cv.add(x, y + 1, ex8(st.c1, g * f * 0.3f));
  }
}

void Aura::glowRows(uint16_t* fb, const AuraPose& p, float t, float vis, int part) const {
  if (!cfg::BODY_AURA || !body_ || cw_ * ch_ > MAXPX || !g_glow) return;
  const AuraStyle& st = AURA[sign_];
  const float g = cfg::GLOW * st.intensity * vis * (0.55f + 0.20f * fsin(t * 2.1f));
  uint32_t lut[32];
  for (int i = 0; i < 32; ++i) lut[i] = ex8(st.c1, g * i * (1.0f / 31.0f));
  const float inv = 1.0f / p.scale;
  int y0 = (int)(p.ay - ch_ * p.scale), y1 = (int)p.ay, x0 = (int)(p.ax - cw_ * 0.5f * p.scale);
  int dw = (int)(cw_ * p.scale);
  const int step = (int)(inv * 65536.0f);
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < H; ++y) {
    if (part >= 0 && (y & 1) != part) continue;
    int v = (int)((y - y0) * inv);
    if (v >= ch_) break;
    const uint8_t* row = g_glow + v * cw_;
    uint16_t* d = fb + y * W + x0;
    int uf = 0;
    for (int x = 0; x < dw; ++x, uf += step) {
      if ((unsigned)(x0 + x) >= (unsigned)W) continue;
      uint8_t gv = row[uf >> 16];
      if (gv < 16) continue;
      d[x] = bswap(pack(satAdd(expand(bswap(d[x])), lut[gv >> 3])));
    }
  }
}

void Aura::drawFront(uint16_t* fb, const AuraPose& p, float t, float vis) const {
  Canvas cv{fb};
  const AuraStyle& st = AURA[sign_];
  const float g = cfg::GLOW * st.intensity * vis;
  if (cfg::BODY_AURA && body_) {
    // dòng năng lượng chạy từ chân lên đầu: vài vệt sáng ngắn uốn lượn, mờ để không che nhân vật
    const float hgt = ch_ * p.scale - 22.0f;
    for (int i = 0; i < 6; ++i) {
      float off = (i - 2.5f) * 17.0f, u = frac(t * (0.33f + 0.05f * (i % 3)) + hashf(i + 7));
      for (int j = 0; j < 20; ++j) {
        float q = u - j * 0.012f;
        if (q < 0) break;
        float y = p.feetY - 4.0f - q * hgt, x = p.cx + off * (1.0f - 0.35f * q) + 5.0f * fsin(q * 7.0f + i * 1.7f + t * 1.4f);
        float f = (1.0f - j / 20.0f) * (q < 0.1f ? q * 10.0f : 1.0f) * (u > 0.85f ? (1.0f - u) * 6.7f : 1.0f);
        cv.add((int)x, (int)y, ex8(j < 3 ? st.c2 : st.c1, g * 0.55f * f));
      }
    }
    for (const P& q : p_) {                                    // hạt nhỏ quanh thân
      if (q.life <= 0 || q.kind != 1) continue;
      float f = fsin(q.life * q.inv * 3.1416f);
      int x = (int)q.x, y = (int)q.y;
      cv.add(x, y, ex8(q.c2 ? WHITE : st.c2, g * f));
      uint32_t h = ex8(st.c1, g * f * 0.45f);
      cv.add(x + 1, y, h); cv.add(x - 1, y, h); cv.add(x, y + 1, h); cv.add(x, y - 1, h);
    }
  }
  if (cfg::GROUND_AURA) {                                       // nửa trước của vòng ngoài vắt qua trước bàn chân
    int n = 150;
    for (int i = 0; i < n; ++i) {
      float a = 3.1416f * i / n;
      if (frac((a + t * 0.3f * st.speed) * (30.0f / 6.2832f)) > 0.5f) continue;
      cv.add((int)(p.cx + 86.0f * fcos(a) + 0.5f), (int)(p.feetY + 86.0f * SQ * fsin(a) + 0.5f), ex8(st.c2, g * 0.35f));
    }
  }
  if (cfg::SPARKLES)
    for (const Spark& s : s_) {
      if (s.life <= 0) continue;
      float k = g * 1.2f * fsin(s.life * s.inv * 3.1416f);
      int x = (int)s.x, y = (int)s.y;
      cv.add(x, y, ex8(WHITE, k));
      for (int a = 1; a <= s.size; ++a) {
        uint32_t e = ex8(a == 1 ? WHITE : st.c2, k * (1.0f - (float)a / (s.size + 1)));
        cv.add(x + a, y, e); cv.add(x - a, y, e); cv.add(x, y + a, e); cv.add(x, y - a, e);
      }
    }
}

} // namespace chibi
