#pragma once
#include <stdint.h>
#include "chibi_px.hpp"

// Hiệu ứng 2D của cảnh chibi: hệ hạt dùng chung và phần hình học riêng cho chiêu của từng cung.
// Chỉ nhận vị trí nhân vật, không biết gì về sprite hay trạng thái hoạt hình.
namespace chibi {

class Fx {
public:
  enum Kind : uint8_t { DOT, RING, STREAK, SQUARE, PLUS };
  void reset() { n_ = 0; acc_ = accSkill_ = 0; }
  void update(float dt);
  void emit(Kind k, float x, float y, float vx, float vy, float life, const uint8_t* col, int size, float grav = 0, bool front = false);
  void ambient(int sign, float x, float feetY, float dir, float dt);           // hạt nền riêng của cung, luôn chạy
  void skillEmit(int sign, float x, float feetY, float dir, float t, float dt, float c);   // hạt của chiêu, c = cường độ 0..1
  void skillDraw(const Canvas& cv, int sign, float x, float feetY, float dir, float t, float c) const;   // hình học của chiêu
  void hit(float x, float y, const uint8_t* col);                              // tia trúng đích
  void burst(float x, float y, const uint8_t* col, int n, float speed, Kind k = DOT);
  void draw(const Canvas& cv, bool front) const;
  int  count() const { return n_; }
  float rnd();                                    // 0..1
  float rs(float a, float b) { return a + (b - a) * rnd(); }

private:
  struct P { float x, y, vx, vy, grav, life, inv, ph; uint8_t r, g, b, kind, size, front; };
  static constexpr int MAXP = 180;
  P     p_[MAXP];
  int   n_ = 0;
  float acc_ = 0, accSkill_ = 0, clock_ = 0;
  uint32_t seed_ = 0x1234567u;
};

} // namespace chibi
