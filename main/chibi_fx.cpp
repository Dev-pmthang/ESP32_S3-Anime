#include "chibi_fx.hpp"
#include <math.h>

namespace chibi {

float SIN_LUT[1024];
void initLut() {
  for (int i = 0; i < 1024; ++i) SIN_LUT[i] = sinf(i * (6.2831853f / 1024.0f));
}

void Canvas::ring(float cx, float cy, float rx, float ry, uint32_t e, int n, float a0, float a1) const {
  for (int i = 0; i < n; ++i) {
    float a = a0 + (a1 - a0) * i / n;
    add((int)(cx + rx * fcos(a) + 0.5f), (int)(cy + ry * fsin(a) + 0.5f), e);
  }
}

namespace {
const uint8_t C_FIRE[3] = {255, 110, 30}, C_FIRE2[3] = {255, 210, 70}, C_LEAF[3] = {90, 255, 120}, C_ROCK[3] = {200, 160, 100};
const uint8_t C_BLUE[3] = {100, 170, 255}, C_AQUA[3] = {90, 200, 255}, C_GOLD[3] = {255, 205, 80}, C_WHITE[3] = {235, 240, 255};
const uint8_t C_VIOLET[3] = {185, 130, 255}, C_POISON[3] = {190, 80, 255}, C_ICE[3] = {160, 235, 255}, C_PINK[3] = {255, 140, 220};
const uint8_t C_EMBER[3] = {255, 130, 60}, C_VENOM[3] = {130, 255, 150};
inline float hashf(int i) { uint32_t h = (uint32_t)i * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (h & 0xFFFF) / 65535.0f; }
} // namespace

float Fx::rnd() {
  seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
  return (seed_ & 0xFFFFFF) / 16777215.0f;
}

void Fx::emit(Kind k, float x, float y, float vx, float vy, float life, const uint8_t* col, int size, float grav, bool front) {
  if (n_ >= MAXP) return;
  P& p = p_[n_++];
  p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.grav = grav; p.life = life; p.inv = 1.0f / life; p.ph = rnd() * 6.28f;
  p.r = col[0]; p.g = col[1]; p.b = col[2]; p.kind = k; p.size = (uint8_t)size; p.front = front;
}

void Fx::update(float dt) {
  clock_ += dt;
  for (int i = 0; i < n_;) {
    P& p = p_[i];
    p.life -= dt;
    if (p.life <= 0 || p.y > H + 8 || p.y < -30) { p_[i] = p_[--n_]; continue; }
    p.vy += p.grav * dt;
    p.x += (p.vx + (p.kind == RING || p.kind == STREAK ? 9.0f * sinf(clock_ * 3.0f + p.ph) : 0.0f)) * dt;
    p.y += p.vy * dt;
    ++i;
  }
}

void Fx::burst(float x, float y, const uint8_t* col, int n, float speed, Kind k) {
  for (int i = 0; i < n; ++i) {
    float a = rnd() * 6.2832f, s = speed * rs(0.4f, 1.0f);
    emit(k, x, y, s * cosf(a), s * sinf(a), rs(0.3f, 0.7f), col, 2, 60.0f, true);
  }
}

void Fx::hit(float x, float y, const uint8_t* col) {
  burst(x, y, C_WHITE, 10, 150.0f, STREAK);
  burst(x, y, col, 14, 110.0f, DOT);
  emit(PLUS, x, y, 0, 0, 0.28f, C_WHITE, 9, 0, true);
}

// Hạt nền: mỗi cung một kiểu, chạy suốt
void Fx::ambient(int sign, float x, float fy, float dir, float dt) {
  static const float RATE[12] = {16, 7, 8, 7, 14, 8, 8, 10, 8, 9, 12, 7};
  acc_ += RATE[sign] * dt;
  while (acc_ >= 1.0f) {
    acc_ -= 1.0f;
    float px = x + rs(-40, 40);
    switch (sign) {
      case 0: emit(DOT, px, fy - rs(0, 26), rs(-8, 8), -rs(30, 75), rs(0.5f, 1.0f), rnd() < 0.3f ? C_FIRE2 : C_FIRE, 2); break;
      case 1: if (rnd() < 0.75f) emit(STREAK, x + rs(-60, 60), fy - rs(110, 160), rs(-14, 14), rs(18, 34), rs(2.0f, 3.2f), C_LEAF, 2);
              else { emit(SQUARE, px, fy - 2, rs(-12, 12), -rs(30, 60), rs(0.5f, 0.9f), C_ROCK, 2, 170.0f); } break;
      case 2: emit(DOT, x + rs(-48, 48), fy - rs(10, 140), rs(-10, 10), rs(-14, 6), rs(0.6f, 1.2f), rnd() < 0.5f ? C_BLUE : C_WHITE, 1 + (rnd() < 0.3f)); break;
      case 3: emit(RING, px, fy - rs(0, 20), rs(-5, 5), -rs(16, 34), rs(1.4f, 2.4f), C_AQUA, 2 + (int)rs(0, 2.99f), 0, rnd() < 0.4f); break;
      case 4: emit(DOT, px, fy - rs(0, 40), rs(-10, 10), -rs(35, 85), rs(0.5f, 1.0f), rnd() < 0.5f ? C_GOLD : C_FIRE2, 2); break;
      case 5: emit(STREAK, x + rs(-50, 50), fy - rs(0, 70), rs(-10, 10), -rs(14, 30), rs(1.6f, 2.6f), rnd() < 0.7f ? C_LEAF : C_WHITE, 2, 0, rnd() < 0.4f); break;
      case 6: emit(DOT, x + rs(-52, 52), fy - rs(0, 120), rs(-4, 4), -rs(8, 20), rs(1.2f, 2.2f), rnd() < 0.55f ? C_GOLD : C_VIOLET, 1 + (rnd() < 0.35f)); break;
      case 7: emit(DOT, px, fy - rs(0, 16), rs(-6, 6), -rs(14, 40), rs(0.9f, 1.6f), rnd() < 0.8f ? C_POISON : C_VENOM, 2); break;
      case 8: emit(STREAK, x + rs(-45, 45), fy - rs(0, 110), -dir * rs(15, 40), -rs(12, 30), rs(0.6f, 1.1f), C_EMBER, 2); break;
      case 9: if (rnd() < 0.6f) emit(STREAK, x + rs(-60, 60), fy - rs(110, 165), rs(-6, 6), rs(30, 60), rs(1.4f, 2.2f), C_ICE, 2);
              else { emit(DOT, px, fy - rs(0, 100), 0, -rs(4, 12), rs(0.8f, 1.5f), C_WHITE, 1); } break;
      case 10: if (rnd() < 0.6f) emit(DOT, x - dir * rs(20, 32), fy - rs(52, 62), -dir * rs(10, 45), -rs(0, 30), rs(0.6f, 0.9f), C_AQUA, 2, 230.0f, true);   // nước rót từ bình
               else { emit(RING, px, fy - rs(0, 30), rs(-5, 5), -rs(16, 30), rs(1.4f, 2.2f), C_BLUE, 2 + (int)rs(0, 1.99f)); } break;
      default: emit(RING, x + rs(-50, 50), fy - rs(0, 60), rs(-5, 5), -rs(12, 26), rs(1.6f, 2.6f), rnd() < 0.5f ? C_PINK : C_BLUE, 2 + (int)rs(0, 1.99f)); break;
    }
  }
}

// Hạt của chiêu
void Fx::skillEmit(int sign, float x, float fy, float dir, float t, float dt, float c) {
  static const float RATE[12] = {75, 45, 30, 40, 60, 50, 30, 40, 9, 50, 60, 35};
  accSkill_ += RATE[sign] * c * dt;
  float my = fy - 70.0f;
  while (accSkill_ >= 1.0f) {
    accSkill_ -= 1.0f;
    float a = rnd() * 6.2832f;
    switch (sign) {
      case 0: emit(DOT, x + 48 * cosf(a), fy - 2 + 10 * sinf(a), rs(-12, 12), -rs(70, 170), rs(0.4f, 0.9f), rnd() < 0.4f ? C_FIRE2 : C_FIRE, 2, 0, sinf(a) > 0); break;
      case 1: if (rnd() < 0.55f) emit(SQUARE, x + rs(-62, 62), fy - 2, rs(-50, 50), -rs(110, 210), rs(0.7f, 1.1f), C_ROCK, 2 + (int)rs(0, 2.99f), 380.0f, rnd() < 0.5f);
              else { emit(STREAK, x + rs(-60, 60), fy - rs(0, 30), rs(-40, 40), -rs(40, 110), rs(0.8f, 1.4f), C_LEAF, 2, 60.0f); } break;
      case 2: emit(DOT, x + rs(-70, 70), my + rs(-55, 55), rs(-30, 30), rs(-30, 30), rs(0.3f, 0.7f), rnd() < 0.5f ? C_BLUE : C_WHITE, 2, 0, true); break;
      case 3: emit(RING, x + rs(-75, 75), fy - rs(0, 14), rs(-10, 10), -rs(30, 80), rs(1.0f, 1.8f), rnd() < 0.7f ? C_AQUA : C_WHITE, 2 + (int)rs(0, 3.99f), 0, rnd() < 0.5f); break;
      case 4: emit(DOT, x + 20 * cosf(a), my + 28 * sinf(a), 120 * cosf(a), 120 * sinf(a), rs(0.35f, 0.7f), rnd() < 0.6f ? C_GOLD : C_FIRE2, 2, 0, true); break;
      case 5: { float aa = t * 9.0f + rnd(); emit(STREAK, x + 52 * cosf(aa), fy - rs(0, 20) + 9 * sinf(aa), -40 * sinf(aa), -rs(60, 120), rs(0.8f, 1.3f), rnd() < 0.7f ? C_LEAF : C_WHITE, 2, 0, sinf(aa) > 0); } break;
      case 6: emit(DOT, x + (rnd() < 0.5f ? -38 : 38) + rs(-9, 9), fy - 172, rs(-6, 6), rs(20, 60), rs(0.6f, 1.1f), rnd() < 0.7f ? C_GOLD : C_WHITE, 2, 0, true); break;
      case 7: emit(DOT, x + rs(-66, 66), fy - rs(0, 45), rs(-10, 10), -rs(40, 110), rs(0.5f, 1.0f), rnd() < 0.7f ? C_POISON : C_VENOM, 2, 0, rnd() < 0.5f); break;
      case 8: { float yy = my + rs(-30, 26);                                  // mũi tên sáng bay theo hướng nhìn
                emit(STREAK, x + dir * 34, yy, dir * rs(300, 380), rs(-12, 12), 0.6f, C_FIRE2, 6, 0, true);
                emit(STREAK, x + dir * 34, yy + 1, dir * 330, 0, 0.6f, C_WHITE, 3, 0, true); } break;
      case 9: if (rnd() < 0.6f) emit(STREAK, x + rs(-80, 80), fy - rs(150, 200), rs(-10, 10), rs(140, 230), 1.0f, rnd() < 0.7f ? C_ICE : C_WHITE, 3, 0, rnd() < 0.5f);
              else { emit(DOT, x + rs(-70, 70), fy - rs(0, 20), rs(-20, 20), -rs(20, 70), rs(0.5f, 1.0f), C_ICE, 2); } break;
      case 10: emit(DOT, x + 60 * cosf(a), my + 18 * sinf(a), -150 * sinf(a), 45 * cosf(a) - 20, rs(0.4f, 0.8f), rnd() < 0.7f ? C_AQUA : C_WHITE, 2, 0, sinf(a) > 0); break;
      default: emit(RING, x + rs(-80, 80), fy - rs(0, 110), rs(-12, 12), -rs(20, 60), rs(1.0f, 1.8f), rnd() < 0.5f ? C_PINK : C_BLUE, 2 + (int)rs(0, 3.99f), 0, rnd() < 0.5f); break;
    }
  }
}

namespace {
// một con cá linh hồn: thân là chuỗi đốm sáng thuôn dần, đuôi chữ V
void fish(const Canvas& cv, float x, float y, float hx, float hy, const uint8_t* col, float k, float wag) {
  float nx = -hy, ny = hx;
  uint32_t e = ex8(col, k * 0.55f), rim = ex8(C_WHITE, k * 0.5f);
  for (float i = -11.0f; i <= 11.0f; i += 0.7f) {                 // thân hình thoi tròn, đặc
    float q = i / 11.0f, w = 5.5f * sqrtf(1.0f - q * q) * (1.0f - 0.25f * q);
    for (float o = -w; o <= w; o += 0.7f) cv.add((int)(x + hx * i + nx * o + 0.5f), (int)(y + hy * i + ny * o + 0.5f), e);
    cv.add((int)(x + hx * i + nx * w + 0.5f), (int)(y + hy * i + ny * w + 0.5f), rim);
    cv.add((int)(x + hx * i - nx * w + 0.5f), (int)(y + hy * i - ny * w + 0.5f), rim);
  }
  float tx = x - hx * 10.0f, ty = y - hy * 10.0f;                 // đuôi chữ V quẫy
  uint32_t et = ex8(col, k);
  for (float o = -1.0f; o <= 1.0f; o += 0.25f) cv.line(tx, ty, tx - hx * 10 + nx * (o * 8 + wag), ty - hy * 10 + ny * (o * 8 + wag), ex8(col, k * 0.35f));
  cv.line(tx, ty, tx - hx * 10 + nx * (8 + wag), ty - hy * 10 + ny * (8 + wag), et);
  cv.line(tx, ty, tx - hx * 10 - nx * (8 - wag), ty - hy * 10 - ny * (8 - wag), et);
  int ex_ = (int)(x + hx * 6 + nx * 2 + 0.5f), ey = (int)(y + hy * 6 + ny * 2 + 0.5f);   // mắt
  cv.add(ex_, ey, ex8(C_WHITE, 1)); cv.add(ex_ + 1, ey, ex8(C_WHITE, 1));
}
} // namespace

void Fx::skillDraw(const Canvas& cv, int sign, float x, float fy, float dir, float t, float c) const {
  float my = fy - 70.0f;
  if (sign == 11) {                                   // Song Ngư: hai cá linh hồn bơi vòng số 8, luôn có mặt
    float sp = 1.5f + 2.2f * c, R = 66.0f + 10.0f * c;
    for (int i = 0; i < 2; ++i) {
      float a = t * sp + i * 3.14159f;
      float px = x + R * cosf(a), py = my - 6 + 34.0f * sinf(2.0f * a) * 0.5f + 22.0f * sinf(a);
      float hx = -R * sinf(a), hy = 34.0f * cosf(2.0f * a) + 22.0f * cosf(a);
      float l = sqrtf(hx * hx + hy * hy) + 1e-3f;
      fish(cv, px, py, hx / l, hy / l, i ? C_PINK : C_BLUE, 0.75f + 0.25f * c, 2.0f * sinf(t * 9.0f + i));
    }
  }
  if (c <= 0.01f) return;
  switch (sign) {
    case 0:                                           // Bạch Dương: cột lửa quanh chân
      for (int i = 0; i < 7; ++i) {
        float px = x - 60 + i * 20, h = (34 + 30 * hashf(i + (int)(t * 14) * 7)) * c;
        cv.line(px, fy, px + 3 * sinf(t * 11 + i), fy - h, ex8(C_FIRE, 0.9f * c));
        cv.line(px + 1, fy, px + 1 + 3 * sinf(t * 11 + i), fy - h * 0.6f, ex8(C_FIRE2, 0.9f * c));
      } break;
    case 1: {                                         // Kim Ngưu: mặt đất nứt
      float px = x - 78, py = fy + 1;
      for (int i = 0; i < 13; ++i) { float nx2 = px + 12, ny2 = fy + 1 + (hashf(i * 3 + 1) - 0.5f) * 12 * c; cv.line(px, py, nx2, ny2, ex8(C_LEAF, 0.8f * c)); cv.line(px, py - 1, nx2, ny2 - 1, ex8(C_ROCK, 0.6f * c)); px = nx2; py = ny2; }
    } break;
    case 3:                                           // Cự Giải: hai lớp sóng
      for (int xx = 0; xx < W; ++xx) {
        float y1 = fy - 6 - 11 * c * sinf(xx * 0.075f + t * 6.0f), y2 = fy - 2 - 8 * c * sinf(xx * 0.11f - t * 4.5f);
        cv.add(xx, (int)y1, ex8(C_AQUA, 0.9f * c)); cv.add(xx, (int)y1 + 1, ex8(C_AQUA, 0.7f * c)); cv.add(xx, (int)y1 + 2, ex8(C_AQUA, 0.3f * c)); cv.add(xx, (int)y2, ex8(C_BLUE, 0.8f * c)); cv.add(xx, (int)y2 + 1, ex8(C_BLUE, 0.4f * c));
      } break;
    case 4:                                           // Sư Tử: tia vàng toả tròn như bờm
      for (int i = 0; i < 14; ++i) {
        float a = i * (6.2832f / 14) + t * 1.2f, r0 = 52 + 5 * sinf(t * 9 + i), r1 = r0 + (16 + 16 * (i & 1)) * c;
        cv.line(x + r0 * cosf(a), my + r0 * 1.05f * sinf(a), x + r1 * cosf(a), my + r1 * 1.05f * sinf(a), ex8(i & 1 ? C_GOLD : C_FIRE2, c));
      } break;
    case 5:                                           // Xử Nữ: xoáy lá hình lò xo
      for (int k = 0; k < 46; ++k) {
        float a = t * 5.0f + k * 0.33f, s = sinf(a);
        { int qx = (int)(x + 56 * cosf(a)), qy = (int)(fy - k * 3.4f * c + 7 * s); uint32_t e = ex8(k % 3 ? C_LEAF : C_WHITE, c * (0.55f + 0.45f * s)); cv.add(qx, qy, e); cv.add(qx + 1, qy, e); cv.add(qx, qy + 1, e); }
      } break;
    case 6: {                                         // Thiên Bình: cái cân vàng lơ lửng trên đầu
      float by = fy - 178, tilt = 8.0f * sinf(t * 2.6f) * c;
      uint32_t e = ex8(C_GOLD, c), e2 = ex8(C_FIRE2, 0.6f * c);
      cv.line(x - 38, by + tilt, x + 38, by - tilt, e); cv.line(x - 38, by + tilt + 1, x + 38, by - tilt + 1, e2);
      cv.line(x, by - 7, x, by + 4, e); cv.ring(x, by - 9, 2.5f, 2.5f, e, 10);
      for (int s = -1; s <= 1; s += 2) {
        float px = x + s * 38, py = by - s * tilt;
        cv.line(px, py, px - 9, py + 15, e2); cv.line(px, py, px + 9, py + 15, e2);
        cv.ring(px, py + 15, 11, 4.5f, e, 22, 0, 3.1416f); cv.line(px - 11, py + 15, px + 11, py + 15, e);
      }
    } break;
    case 7:                                           // Bọ Cạp: gai năng lượng mọc từ đất
      for (int i = 0; i < 8; ++i) {
        float px = x - 70 + i * 20, h = (26 + 26 * hashf(i + 3)) * c * (0.6f + 0.4f * fabsf(sinf(t * 5.0f + i * 1.3f)));
        uint32_t e = ex8(i & 1 ? C_POISON : C_VIOLET, c);
        cv.line(px - 5, fy, px, fy - h, e); cv.line(px + 5, fy, px, fy - h, e); cv.line(px, fy, px, fy - h * 0.7f, ex8(C_VENOM, 0.5f * c));
      } break;
    case 8: {                                         // Nhân Mã: cây cung năng lượng
      float bx = x + dir * 26;
      uint32_t e = ex8(C_FIRE2, c);
      for (int k = 0; k < 2; ++k) cv.ring(bx - dir * 8 + k * dir, my, dir * 30.0f, 44.0f * c, e, 40, -1.15f, 1.15f);
      float ex_ = bx - dir * 8 + dir * 30 * cosf(1.15f), ey = 44.0f * c * sinf(1.15f);
      cv.line(ex_, my - ey, ex_, my + ey, ex8(C_WHITE, 0.6f * c));
    } break;
    case 9:                                           // Ma Kết: tinh thể băng
      for (int i = 0; i < 6; ++i) {
        float px = x - 66 + i * 26 + 6 * hashf(i), h = (30 + 34 * hashf(i + 11)) * c, w = 6;
        uint32_t e = ex8(C_ICE, c);
        cv.line(px - w, fy, px - w * 0.5f, fy - h * 0.7f, e); cv.line(px + w, fy, px + w * 0.5f, fy - h * 0.7f, e);
        cv.line(px - w * 0.5f, fy - h * 0.7f, px, fy - h, e); cv.line(px + w * 0.5f, fy - h * 0.7f, px, fy - h, e);
        cv.line(px, fy, px, fy - h, ex8(C_WHITE, 0.45f * c));
      } break;
    case 10:                                          // Bảo Bình: hai vòng nước xoay quanh người
      for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 60; ++i) {
          float a = i * (6.2832f / 60) + t * (k ? -3.0f : 3.6f);
          if ((i / 5) & 1) continue;
          float rx = 80 * c, px = x + rx * cosf(a), py = my + (k ? 30 : -6) + (16 + 6 * k) * sinf(a) + (k ? -0.25f : 0.25f) * rx * cosf(a);
          cv.add((int)px, (int)py, ex8(k ? C_BLUE : C_AQUA, c * (0.6f + 0.4f * sinf(a)))); cv.add((int)px, (int)py + 1, ex8(C_AQUA, 0.6f * c)); cv.add((int)px + 1, (int)py, ex8(C_AQUA, 0.6f * c));
        }
      break;
    default: break;
  }
}

void Fx::draw(const Canvas& cv, bool front) const {
  for (int i = 0; i < n_; ++i) {
    const P& p = p_[i];
    if ((bool)p.front != front) continue;
    float f = p.life * p.inv;
    f = f > 0.7f ? (1.0f - f) / 0.3f + 0.15f : f / 0.7f;
    if (f > 1) f = 1;
    uint8_t col[3] = {p.r, p.g, p.b};
    uint32_t e = ex8(col, f);
    int x = (int)(p.x + 0.5f), y = (int)(p.y + 0.5f);
    switch (p.kind) {
      case DOT:
        cv.add(x, y, e);
        if (p.size >= 2) { uint32_t h = ex8(col, f * 0.45f); cv.add(x + 1, y, h); cv.add(x - 1, y, h); cv.add(x, y + 1, h); cv.add(x, y - 1, h); }
        break;
      case RING: cv.ring(p.x, p.y, p.size, p.size, e, 6 + p.size * 3); cv.add(x - 1, y - 1, ex8(col, f * 0.5f)); break;
      case STREAK: { float l = 0.012f * p.size; cv.line(p.x, p.y, p.x - p.vx * l - 1.5f * sinf(p.ph), p.y - p.vy * l - 1.5f * cosf(p.ph), e); } break;
      case SQUARE: for (int a = 0; a < p.size; ++a) for (int b = 0; b < p.size; ++b) cv.add(x + a, y + b, e); break;
      default: for (int a = -(int)p.size; a <= (int)p.size; ++a) { cv.add(x + a, y, e); cv.add(x, y + a, e); } break;
    }
  }
}

} // namespace chibi
