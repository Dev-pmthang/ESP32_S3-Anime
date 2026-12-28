#include "chibi_anim.hpp"
#include <math.h>

namespace chibi {

const StateInfo STATE_INFO[N_STATE] = {
  {"IDLE", 0, false},     {"HAPPY", 1.5f, false},     {"ANGRY", 1.3f, false}, {"SAD", 2.2f, false},
  {"SURPRISED", 1.0f, false}, {"SLEEP", 4.5f, false}, {"WALK", 0, false},     {"RUN", 0, false},
  {"JUMP", 0.85f, true},  {"ATTACK", 0.75f, true},    {"SKILL", 2.6f, true},  {"ENTER", 0.65f, true},
  {"EXIT", 0.45f, true},
};

namespace {
constexpr float BLEND_S = 0.15f;
inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float smooth(float v) { v = clamp01(v); return v * v * (3 - 2 * v); }
inline float lerp(float a, float b, float k) { return a + (b - a) * k; }

Pose target(State s, float t, float u, float clock, float dir) {
  Pose p;
  // nhịp thở và lắc lư luôn có
  float breath = sinf(clock * 2.2f);
  p.sy = 1.0f + 0.016f * breath;
  p.sx = 1.0f - 0.009f * breath;
  p.sh = 0.012f * sinf(clock * 1.1f);
  switch (s) {
    case HAPPY: {                                    // nhảy tưng ba nhịp, bẹp xuống lúc chạm đất
      float f = u * 3.0f; f -= floorf(f);
      float q = 4.0f * f * (1.0f - f);
      p.oy = 17.0f * q; p.sy = 0.93f + 0.14f * q; p.sx = 1.06f - 0.09f * q;
      p.sh = 0.03f * sinf(t * 9.0f);
    } break;
    case ANGRY:                                      // rung ngang, chúi người tới, ánh đỏ nhấp nháy
      p.ox = 2.6f * sinf(t * 62.0f); p.sh = 0.06f * dir; p.sy *= 0.97f; p.sx *= 1.03f;
      p.tint = 0.20f + 0.18f * sinf(t * 21.0f);
      break;
    case SAD:                                        // cúi thấp, tối đi
      p.sy = 0.94f + 0.008f * breath; p.sx = 1.02f; p.sh = 0.035f * dir; p.br = 0.60f;
      break;
    case SURPRISED: {                                // giật nảy lùi lại rồi đứng sững
      float k = clamp01(u / 0.18f), back = 1.0f - smooth((u - 0.75f) / 0.25f);
      p.oy = 11.0f * sinf(k * 3.14159f); p.sy = 1.0f + 0.13f * (1.0f - smooth(u / 0.5f)); p.sx = 2.0f - p.sy;
      p.ox = -7.0f * dir * k * back; p.sh = -0.05f * dir * back; p.tint = 0.5f * (1.0f - clamp01(u / 0.15f));
    } break;
    case SLEEP:                                      // thở chậm, sâu, người chùng xuống
      p.sy = 0.93f + 0.028f * sinf(clock * 1.3f); p.sx = 1.04f - 0.012f * sinf(clock * 1.3f);
      p.sh = 0.055f * dir; p.br = 0.48f;
      break;
    case WALK: {
      float b = fabsf(sinf(t * 8.5f));
      p.oy = 3.2f * b; p.sh = 0.035f * dir + 0.022f * sinf(t * 8.5f); p.sy *= 1.0f - 0.02f * (1.0f - b);
    } break;
    case RUN: {
      float b = fabsf(sinf(t * 15.0f));
      p.oy = 4.5f * b; p.sh = 0.13f * dir; p.sx = 1.04f; p.sy = 0.97f - 0.02f * (1.0f - b);
    } break;
    case JUMP:                                       // nhún, bật lên theo parabol, tiếp đất bẹp
      if (u < 0.15f) { float k = u / 0.15f; p.sy = 1.0f - 0.20f * k; p.sx = 1.0f + 0.13f * k; }
      else if (u < 0.85f) { float a = (u - 0.15f) / 0.70f; p.oy = 40.0f * 4.0f * a * (1.0f - a); p.sy = 1.09f; p.sx = 0.94f; }
      else { float k = (u - 0.85f) / 0.15f; p.sy = 0.84f + 0.16f * k; p.sx = 1.12f - 0.12f * k; }
      break;
    case ATTACK:                                     // lấy đà, lao tới, thu về
      if (u < 0.25f) { float k = smooth(u / 0.25f); p.ox = -9.0f * dir * k; p.sh = -0.09f * dir * k; p.sy = 1.0f - 0.05f * k; }
      else if (u < 0.45f) { float k = smooth((u - 0.25f) / 0.20f); p.ox = dir * lerp(-9.0f, 27.0f, k); p.sh = dir * lerp(-0.09f, 0.17f, k); p.sx = 1.0f + 0.07f * k; }
      else { float k = smooth((u - 0.45f) / 0.55f); p.ox = dir * 27.0f * (1.0f - k); p.sh = dir * 0.17f * (1.0f - k); }
      p.tint = 0.35f * clamp01(1.0f - fabsf(u - 0.42f) / 0.08f);
      break;
    case SKILL: {                                    // lơ lửng, toả sáng
      float c = smooth(u / 0.15f) * (1.0f - smooth((u - 0.82f) / 0.18f));
      p.oy = 9.0f * c + 1.5f * sinf(t * 5.0f) * c; p.sy = 1.0f + 0.03f * c; p.sh = 0;
      p.tint = c * (0.16f + 0.10f * sinf(t * 13.0f));
    } break;
    case ENTER: {                                    // hiện ra từ cột sáng
      float k = smooth(u / 0.7f);
      p.sx = 0.05f + 0.95f * k; p.sy = 1.0f + 0.55f * (1.0f - k); p.tint = 1.0f - smooth(u); p.sh = 0;
    } break;
    case EXIT: {                                     // thu lại thành cột sáng
      float k = smooth(u);
      p.sx = 1.0f - 0.96f * k; p.sy = 1.0f + 0.6f * k; p.tint = k; p.sh = 0;
    } break;
    default: break;
  }
  return p;
}
} // namespace

void Animator::set(State s) {
  from_ = last_;
  st_ = s; t_ = 0; blend_ = 0; fired_ = 0;
}

float Animator::u() const {
  float d = STATE_INFO[st_].dur;
  if (d <= 0) return 0;
  float v = t_ / d;
  return v > 1 ? 1 : v;
}

bool Animator::update(float dt) {
  t_ += dt; blend_ += dt / BLEND_S;
  float d = STATE_INFO[st_].dur;
  return d > 0 && t_ >= d;
}

bool Animator::once(int bit, float atU) {
  if ((fired_ >> bit) & 1u) return false;
  if (u() < atU) return false;
  fired_ |= 1u << bit;
  return true;
}

Pose Animator::pose(float clock, float dir) {
  Pose p = target(st_, t_, u(), clock, dir);
  if (blend_ < 1) {
    float k = smooth(blend_);
    p.ox = lerp(from_.ox, p.ox, k); p.oy = lerp(from_.oy, p.oy, k);
    p.sx = lerp(from_.sx, p.sx, k); p.sy = lerp(from_.sy, p.sy, k);
    p.sh = lerp(from_.sh, p.sh, k); p.br = lerp(from_.br, p.br, k); p.tint = lerp(from_.tint, p.tint, k);
  }
  last_ = p;
  return p;
}

} // namespace chibi
