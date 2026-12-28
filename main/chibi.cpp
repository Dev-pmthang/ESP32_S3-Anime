// Nhân vật chibi 12 cung hoàng đạo - xem chibi.hpp
#include "chibi.hpp"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace chibi {
namespace {

// Nhãn biểu cảm của từng khuôn mặt, theo thứ tự trên tấm ảnh gốc (hàng trên trái, trên phải, giữa trái, ...).
// Tấm ảnh chỉ có 6 khuôn mặt mỗi cung nên mỗi cung chỉ có một phần của 9 loại biểu cảm.
enum : uint8_t { NEUTRAL, E_HAPPY, E_ANGRY, COOL, SMIRK, SHY, E_SAD, SLEEPY, SHOCKED, E_END = 0xFF };
const uint8_t EXPR[N_SIGN][NF] = {
  {COOL,    SLEEPY,  E_ANGRY, E_HAPPY, SMIRK,   SHOCKED},   // Aries
  {NEUTRAL, COOL,    SMIRK,   SHY,     E_HAPPY, E_ANGRY},   // Taurus
  {NEUTRAL, COOL,    SMIRK,   E_HAPPY, SHOCKED, E_SAD},     // Gemini
  {NEUTRAL, SMIRK,   E_ANGRY, SHOCKED, COOL,    E_SAD},     // Cancer
  {E_HAPPY, E_ANGRY, E_HAPPY, SHOCKED, COOL,    SLEEPY},    // Leo
  {COOL,    SMIRK,   NEUTRAL, E_ANGRY, SHOCKED, SHY},       // Virgo
  {E_HAPPY, SMIRK,   NEUTRAL, SLEEPY,  COOL,    SHOCKED},   // Libra
  {COOL,    E_ANGRY, NEUTRAL, SMIRK,   E_SAD,   E_HAPPY},   // Scorpio
  {COOL,    E_HAPPY, E_HAPPY, E_ANGRY, SMIRK,   SHOCKED},   // Sagittarius
  {E_ANGRY, COOL,    NEUTRAL, SMIRK,   E_SAD,   E_HAPPY},   // Capricorn
  {NEUTRAL, SHY,     SMIRK,   COOL,    SHOCKED, E_HAPPY},   // Aquarius
  {SLEEPY,  SHY,     COOL,    E_HAPPY, SHOCKED, E_HAPPY},   // Pisces
};
// Khuôn mặt hợp với từng trạng thái, theo thứ tự ưu tiên; cung nào không có thì giữ khuôn mặt đang hiện
const uint8_t FACE_PREF[N_STATE][5] = {
  {NEUTRAL, COOL, SMIRK, E_END},        // IDLE
  {E_HAPPY, SMIRK, E_END},              // HAPPY
  {E_ANGRY, COOL, E_END},               // ANGRY
  {E_SAD, SHY, SLEEPY, E_END},          // SAD
  {SHOCKED, E_END},                     // SURPRISED
  {SLEEPY, SHY, E_SAD, E_END},          // SLEEP
  {NEUTRAL, COOL, SMIRK, E_END},        // WALK
  {SMIRK, COOL, E_HAPPY, E_END},        // RUN
  {E_HAPPY, SHOCKED, E_END},            // JUMP
  {E_ANGRY, COOL, SMIRK, E_END},        // ATTACK
  {COOL, SMIRK, E_ANGRY, E_END},        // SKILL
  {COOL, NEUTRAL, E_END},               // ENTER
  {E_END},                              // EXIT
};
const char* const SKILL_NAME[N_SIGN] = {"FLAME", "QUAKE", "TWINS", "TIDE", "ROAR", "BLOOM", "JUDGE", "VENOM", "VOLLEY", "FROST", "FLOW", "DREAM"};
// Màu neon của từng cung, lấy theo màu khung trên tấm ảnh
const uint8_t COL[N_SIGN][3] = {
  {255, 60, 70},  {70, 255, 130}, {80, 170, 255},  {60, 160, 255}, {255, 170, 40}, {80, 255, 170},
  {170, 130, 255}, {160, 95, 255}, {255, 95, 55}, {80, 220, 255}, {70, 170, 255}, {205, 125, 255},
};
const uint8_t C_RED[3] = {255, 40, 40}, C_WHITE[3] = {255, 255, 255}, C_PINK[3] = {255, 120, 190}, C_TEAR[3] = {110, 180, 255}, C_DUST[3] = {200, 200, 220};

constexpr int ACT_NEXT = N_STATE;                 // "hành động" sang nhân vật kế
constexpr float SCALE = 0.70f;                    // nhân vật thu nhỏ để có chỗ đi lại
constexpr float GROUND = 222.0f;                  // y của mặt đất (điểm đặt chân)
constexpr float X_MIN = 54.0f, X_MAX = 186.0f;
constexpr float HEAD = CH * SCALE - 12.0f;        // chiều cao đỉnh đầu so với chân
constexpr int FACE_X = 4, FACE_Y = 4, TITLE_X = 132, TITLE_Y = 4, HUD_CX = 186;
constexpr float EXPR_FADE = 0.22f, CLICK_S = 0.36f, STAY_S = 38.0f;
// chế độ trưng bày: nhân vật to hơn, đứng giữa, lơ lửng trên vòng phép
constexpr float SHOW_SCALE = 0.95f, SHOW_FEET = 214.0f, SHOW_STAY_S = 60.0f, STEP_HZ = 1.5f;
const uint8_t C_ARROW[3] = {255, 215, 120}, C_STAR[3] = {255, 240, 200}, C_LASH[3] = {70, 30, 45};

inline uint16_t shade(const uint8_t* c, float k) {
  if (k < 0) k = 0;
  int r = (int)(c[0] * k), g = (int)(c[1] * k), b = (int)(c[2] * k);
  return Gfx::rgb(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float smooth(float v) { v = clamp01(v); return v * v * (3 - 2 * v); }

} // namespace

void Chibi::begin(const uint8_t* art) {
  initLut();
  art_ = (const uint16_t*)art;
  sign_ = 0; x_ = tx_ = 120; dir_ = 1; t_ = 0; pend_ = -1; clicks_ = 0; stay_ = 0; sinceInput_ = 99;
  fx_.reset();
  anim_.set(ENTER);
  setFace(ENTER);
  prevExpr_ = expr_; exprT_ = 9;
}

void Chibi::force(int sign, State s) {
  sign_ = sign; fx_.reset(); pend_ = -1; x_ = 120; dir_ = 1; stay_ = 0;
  start(s);
}

void Chibi::setFace(State s) {
  for (const uint8_t* p = FACE_PREF[s]; *p != E_END; ++p)
    for (int i = 0; i < NF; ++i)
      if (EXPR[sign_][i] == *p) {
        if (i != expr_) { prevExpr_ = expr_; expr_ = i; exprT_ = 0; }
        return;
      }
}

void Chibi::poke() {
  sinceInput_ = 0;
  if (show_) { pend_ = ACT_NEXT; return; }
  ++clicks_; clickT_ = 0;
}

void Chibi::toggleMode() {
  show_ = !show_;
  fx_.reset(); pend_ = -1; clicks_ = 0; x_ = tx_ = 120; dir_ = 1; stay_ = 0; shake_ = 0;
  start(ENTER);
}

void Chibi::start(int a) {
  if (a == ACT_NEXT) { anim_.set(EXIT); return; }
  State s = (State)a;
  if (s == WALK || s == RUN) {
    float d;
    do { tx_ = fx_.rs(X_MIN, X_MAX); d = tx_ - x_; } while (fabsf(d) < 36.0f);
    dir_ = d > 0 ? 1.0f : -1.0f;
  }
  anim_.set(s);
  setFace(s);
}

void Chibi::brain() {
  float r = fx_.rnd();
  State s = r < 0.36f ? WALK : r < 0.48f ? RUN : r < 0.58f ? JUMP : r < 0.68f ? HAPPY : r < 0.76f ? ATTACK : r < 0.86f ? SKILL
          : r < 0.90f ? SLEEP : r < 0.94f ? SURPRISED : r < 0.97f ? ANGRY : SAD;
  start(s);
}

void Chibi::update(float dt) {
  t_ += dt; exprT_ += dt; sinceInput_ += dt; stay_ += dt;
  if (show_) { updateShow(dt); return; }
  if (shake_ > 0) shake_ -= dt * 2.5f;

  // Gom số lần nhấn liên tiếp rồi mới quyết định
  if (clicks_ > 0 && (clickT_ += dt) > CLICK_S) {
    static const State REACT[] = {HAPPY, ANGRY, SAD, SURPRISED, JUMP, ATTACK, HAPPY, SURPRISED};
    pend_ = clicks_ >= 3 ? ACT_NEXT : clicks_ == 2 ? (int)SKILL : (int)REACT[(int)(fx_.rnd() * 7.99f)];
    clicks_ = 0;
  }

  bool done = anim_.update(dt);
  State s = anim_.state();
  if (s == WALK || s == RUN) {
    x_ += dir_ * (s == WALK ? 30.0f : 88.0f) * dt;
    if ((dir_ > 0 && x_ >= tx_) || (dir_ < 0 && x_ <= tx_)) { x_ = tx_; done = true; }
  }
  if (done) {
    if (s == EXIT) {                               // nhân vật cũ đã biến mất: đưa nhân vật kế vào
      sign_ = (sign_ + 1) % N_SIGN; x_ = 120; dir_ = 1; stay_ = 0; fx_.reset();
      expr_ = prevExpr_ = 0; exprT_ = 9;
      start(ENTER);
    } else if (pend_ >= 0) { int a = pend_; pend_ = -1; start(a); }
    else { start(IDLE); idleT_ = fx_.rs(0.9f, 2.6f); }
  } else if (!anim_.locked() && pend_ >= 0) { int a = pend_; pend_ = -1; start(a); }
  s = anim_.state();
  if (s == IDLE) {
    if (stay_ > STAY_S && sinceInput_ > STAY_S) start(ACT_NEXT);   // để yên lâu: tự sang nhân vật kế
    else if ((idleT_ -= dt) <= 0) brain();
  }

  // Sự kiện và hạt theo trạng thái
  s = anim_.state();
  const uint8_t* c = COL[sign_];
  float u = anim_.u(), headY = GROUND - HEAD;
  switch (s) {
    case HAPPY: for (int i = 0; i < 3; ++i) if (anim_.once(i, i / 3.0f + 0.02f)) for (int k = 0; k < 5; ++k)
                  fx_.emit(Fx::PLUS, x_ + fx_.rs(-30, 30), headY + fx_.rs(0, 30), fx_.rs(-20, 20), -fx_.rs(30, 70), fx_.rs(0.6f, 1.0f), k & 1 ? C_PINK : c, 2, 0, true);
                break;
    case ANGRY: if (fx_.rnd() < dt * 9.0f) fx_.emit(Fx::PLUS, x_ + fx_.rs(-34, 34), headY + fx_.rs(-6, 30), 0, -20, 0.35f, C_RED, 3, 0, true); break;
    case SAD:   if (fx_.rnd() < dt * 7.0f) fx_.emit(Fx::DOT, x_ + dir_ * 6 + fx_.rs(-14, 14), headY + 44, fx_.rs(-6, 6), 10, 1.0f, C_TEAR, 2, 190.0f, true); break;
    case JUMP:  if (anim_.once(0, 0.15f) || anim_.once(1, 0.86f)) for (int k = 0; k < 10; ++k)
                  fx_.emit(Fx::DOT, x_ + fx_.rs(-24, 24), GROUND - 2, fx_.rs(-60, 60), -fx_.rs(5, 30), fx_.rs(0.25f, 0.5f), C_DUST, 1);
                if (anim_.once(2, 0.86f)) shake_ = 0.5f;
                break;
    case RUN:   if (fx_.rnd() < dt * 22.0f) fx_.emit(Fx::DOT, x_ - dir_ * 26, GROUND - 2, -dir_ * fx_.rs(10, 50), -fx_.rs(4, 26), fx_.rs(0.25f, 0.5f), C_DUST, 1); break;
    case ATTACK: if (anim_.once(0, 0.40f)) { fx_.hit(x_ + dir_ * 58, GROUND - 62, c); shake_ = 1.0f; } break;
    case SKILL: {
      float cst = smooth(u / 0.15f) * (1.0f - smooth((u - 0.82f) / 0.18f));
      fx_.skillEmit(sign_, x_, GROUND, dir_, t_, dt, cst);
      if (sign_ == 1 && anim_.once(0, 0.15f)) shake_ = 1.0f;
      if (anim_.once(1, 0.12f)) fx_.burst(x_, GROUND - 70, c, 26, 130.0f);
    } break;
    case ENTER: if (anim_.once(0, 0.0f)) fx_.burst(x_, GROUND - 60, c, 24, 120.0f); break;
    default: break;
  }
  if (s != EXIT) fx_.ambient(sign_, x_, GROUND, dir_, dt * (s == SLEEP ? 0.4f : 1.0f));
  fx_.update(dt);
}

// Chép ảnh RGB565 (đã đúng thứ tự byte của màn hình) lên khung, k = độ sáng 0..32, có cắt mép
void Chibi::blit(const uint16_t* src, int w, int h, int x0, int y0, int k) {
  if (k <= 0) return;
  int xa = x0 < 0 ? -x0 : 0, xb = x0 + w > W ? W - x0 : w;
  if (xa >= xb) return;
  for (int y = 0; y < h; ++y) {
    int yy = y0 + y;
    if ((unsigned)yy >= (unsigned)H) continue;
    const uint16_t* s = src + y * w + xa;
    uint16_t* d = fb_ + yy * W + x0 + xa;
    if (k >= 32) { memcpy(d, s, (xb - xa) * sizeof(uint16_t)); continue; }
    for (int x = xa; x < xb; ++x) {
      uint16_t v = *s++;
      *d++ = v ? bswap(pack((expand(bswap(v)) * k) >> 5)) : 0;
    }
  }
}

// Hoà hai ảnh cùng cỡ: mix = 0 (chỉ a) .. 32 (chỉ b), rồi nhân độ sáng k
void Chibi::blitMix(const uint16_t* a, const uint16_t* b, int w, int h, int x0, int y0, int mix, int k) {
  if (mix >= 32 || a == b) { blit(b, w, h, x0, y0, k); return; }
  if (mix <= 0) { blit(a, w, h, x0, y0, k); return; }
  if (k <= 0) return;
  for (int y = 0; y < h; ++y) {
    uint16_t* d = fb_ + (y0 + y) * W + x0;
    const uint16_t* pa = a + y * w;
    const uint16_t* pb = b + y * w;
    for (int x = 0; x < w; ++x) {
      uint32_t e = (expand(bswap(pa[x])) * (32 - mix) + expand(bswap(pb[x])) * mix) >> 5;
      if (k < 32) e = ((e & MASK) * k) >> 5;
      d[x] = bswap(pack(e));
    }
  }
}

// Vẽ sprite có biến dạng quanh điểm đặt chân (ax, ay): co giãn sx/sy, nghiêng sh, lật gương, lọc song tuyến.
// Ảnh nguồn là RGB565 little-endian (chỉ nhân vật toàn thân được lưu kiểu này). Điểm đen là trong suốt. k = độ sáng 0..32, tint = ánh màu cộng thêm; additive = cộng sáng lên nền (bóng mờ).
// wp (tuỳ chọn): biến dạng theo vùng của nhân vật - đầu đưa, chân nhấc, tóc áo gợn, mí mắt.
namespace {
struct SpriteJob {
  Chibi* self; const uint16_t* src; int w, h; float ax, ay, sx, sy, sh; bool flip; int k; uint32_t tint; bool additive; const Warp* wp;
  void (Chibi::*rows)(const uint16_t*, int, int, float, float, float, float, float, bool, int, uint32_t, bool, const Warp*, int);
};
void spriteThunk(void* ctx, int part) {
  SpriteJob* j = (SpriteJob*)ctx;
  (j->self->*(j->rows))(j->src, j->w, j->h, j->ax, j->ay, j->sx, j->sy, j->sh, j->flip, j->k, j->tint, j->additive, j->wp, part);
}
} // namespace

void Chibi::sprite(const uint16_t* src, int w, int h, float ax, float ay, float sx, float sy, float sh, bool flip,
                   int k, uint32_t tint, bool additive, const Warp* wp) {
  if (w == CW && h == CH && extSrc_ != src) scanExtents(src);
  if (!par_) { spriteRows(src, w, h, ax, ay, sx, sy, sh, flip, k, tint, additive, wp, -1); return; }
  SpriteJob j{this, src, w, h, ax, ay, sx, sy, sh, flip, k, tint, additive, wp, &Chibi::spriteRows};
  par_(spriteThunk, &j);                              // hàng chẵn trên nhân kia, hàng lẻ tại chỗ
}

// Cột đầu / cuối có hình của từng hàng, để vòng vẽ bỏ qua phần trong suốt hai bên
void Chibi::scanExtents(const uint16_t* src) {
  for (int y = 0; y < CH; ++y) {
    int lo = CW, hi = -1;
    for (int x = 0; x < CW; ++x) if (src[y * CW + x]) { if (lo == CW) lo = x; hi = x; }
    ext_[y][0] = (uint8_t)(lo == CW ? 255 : lo); ext_[y][1] = (uint8_t)(hi < 0 ? 0 : hi);
  }
  extSrc_ = src;
}

void Chibi::spriteRows(const uint16_t* src, int w, int h, float ax, float ay, float sx, float sy, float sh, bool flip,
                       int k, uint32_t tint, bool additive, const Warp* wp, int part) {
  if (k <= 0 || sx < 0.02f || sy < 0.02f) return;
  if (k > 32) k = 32;
  const Rig* rig = wp ? wp->rig : nullptr;
  float half = w * sx * 0.5f + (rig ? 3.0f : 0.0f);
  int yTop = (int)floorf(ay - h * sy), yBot = (int)ceilf(ay);
  if (yTop < 0) yTop = 0;
  if (yBot > H) yBot = H;
  const int step = (int)((flip ? -65536.0f : 65536.0f) / sx);
  for (int dy = yTop; dy < yBot; ++dy) {
    if (part >= 0 && (dy & 1) != part) continue;
    float hgt = ay - (dy + 0.5f);
    float v = h - hgt / sy - 0.5f;
    float cx = ax + sh * hgt;
    bool legs = false, eyes = false;
    float legW = 0;
    if (rig) {
      float dxs = 0;                                            // lệch ngang của cả hàng (điểm ảnh nguồn)
      if (v < rig->neckV) {                                     // đầu: lệch dần từ cổ trở lên
        float q = (rig->neckV - v) * (1.0f / 14.0f); q = q > 1 ? 1 : q; q = q * q * (3 - 2 * q);
        dxs += wp->headDx * q; v += wp->headDy * q;
        float top = rig->neckV - 44.0f;                         // tóc phía trên mắt gợn nhẹ
        if (v < top) { float r = (top - v) * (1.0f / 30.0f); dxs += wp->swayA * (r > 1 ? 1 : r) * sinf(v * 0.11f + wp->swayPh); }
        if (wp->blink > 0.02f)
          for (int i = 0; i < 2; ++i) if (fabsf(v - rig->eye[i].v) <= rig->eye[i].rv) eyes = true;
      } else if (v > rig->hipV) {                               // từ hông xuống: vạt áo gợn, chân nhấc
        legW = (v - rig->hipV) / (float)(h - 1 - rig->hipV);
        dxs += wp->swayA * 0.7f * legW * sinf(v * 0.13f + wp->swayPh * 1.3f);
        legs = wp->liftL > 0.01f || wp->liftR > 0.01f;
        legW = legW * legW * (3 - 2 * legW);
      }
      cx += dxs * sx * (flip ? -1.0f : 1.0f);
    }
    if (v < 0 || (v > h - 1 && !legs)) continue;
    int vi = (int)v, fy = (int)((v - vi) * 32.0f);
    if (vi > h - 1) vi = h - 1;
    const uint16_t* r0 = src + vi * w;
    const uint16_t* r1 = vi + 1 < h ? r0 + w : r0;
    int xa = (int)ceilf(cx - half), xb = (int)floorf(cx + half);
    if (extSrc_ == src && !legs) {                              // thu hẹp về đoạn có hình của hai hàng nguồn
      int vj = vi + 1 < h ? vi + 1 : vi;
      int lo = ext_[vi][0] < ext_[vj][0] ? ext_[vi][0] : ext_[vj][0], hi = ext_[vi][1] > ext_[vj][1] ? ext_[vi][1] : ext_[vj][1];
      if (lo > hi) continue;
      if (flip) { int t2 = w - 1 - lo; lo = w - 1 - hi; hi = t2; }
      int a2 = (int)floorf(cx + (lo - 1.5f - w * 0.5f) * sx), b2 = (int)ceilf(cx + (hi + 2.5f - w * 0.5f) * sx);
      if (a2 > xa) xa = a2;
      if (b2 < xb) xb = b2;
    }
    if (xa < 0) xa = 0;
    if (xb > W - 1) xb = W - 1;
    // chân: tính sẵn hàng nguồn cho bên trái và bên phải; chỉ dải chuyển tiếp giữa hai chân mới tính từng điểm
    int viL = vi, fyL = fy, viR = vi, fyR = fy;
    bool okL = true, okR = true;
    if (legs) {
      float vl = v + wp->liftL * legW, vr = v + wp->liftR * legW;
      okL = vl <= h - 1; okR = vr <= h - 1;
      viL = (int)vl; fyL = (int)((vl - viL) * 32.0f); viR = (int)vr; fyR = (int)((vr - viR) * 32.0f);
    }
    int uf = (int)((((xa + 0.5f - cx) / sx) * (flip ? -1.0f : 1.0f) + w * 0.5f - 0.5f) * 65536.0f);
    uint16_t* d = fb_ + dy * W + xa;
    for (int dx = xa; dx <= xb; ++dx, ++d, uf += step) {
      int ui = uf >> 16;
      if ((unsigned)ui >= (unsigned)(w - 1)) continue;
      if (legs) {                                               // mỗi bên chân lấy mẫu ở hàng thấp hơn = bàn chân nhấc lên
        if (ui <= rig->splitU - 6) { if (!okL) continue; vi = viL; fy = fyL; }
        else if (ui >= rig->splitU + 6) { if (!okR) continue; vi = viR; fy = fyR; }
        else {
          float q = (ui - (rig->splitU - 6)) * (1.0f / 12.0f);
          float vs = v + (wp->liftL + (wp->liftR - wp->liftL) * q) * legW;
          if (vs > h - 1) continue;
          vi = (int)vs; fy = (int)((vs - vi) * 32.0f);
        }
        r0 = src + vi * w; r1 = vi + 1 < h ? r0 + w : r0;
      }
      uint16_t a = r0[ui];
      if (additive) {                                 // bóng mờ: lấy mẫu gần nhất cho nhẹ
        if (!a) continue;
        uint32_t e = ((expand(a) * k) >> 5) & MASK;
        if (tint) e = satAdd(e, tint);
        *d = bswap(pack(satAdd(e, expand(bswap(*d)))));
        continue;
      }
      uint16_t b = r0[ui + 1], c2 = r1[ui], e2 = r1[ui + 1];
      if (!(a | b | c2 | e2)) continue;
      int fx = (uf >> 11) & 31;
      uint32_t top = ((expand(a) * (32 - fx) + expand(b) * fx) >> 5) & MASK;
      uint32_t bot = ((expand(c2) * (32 - fx) + expand(e2) * fx) >> 5) & MASK;
      uint32_t e = ((top * (32 - fy) + bot * fy) >> 5) & MASK;
      if (eyes)                                                 // mí mắt khép từ trên xuống, viền mi ở mép dưới
        for (int i = 0; i < 2; ++i) {
          float du = (ui - rig->eye[i].u) / (float)rig->eye[i].ru, dv = (v - rig->eye[i].v) / (float)rig->eye[i].rv;
          if (du * du + dv * dv >= 1.0f) continue;
          float lidV = rig->eye[i].v - rig->eye[i].rv + wp->blink * 2.0f * rig->eye[i].rv;
          if (v <= lidV) e = v > lidV - 1.3f ? wp->lash : wp->lid;
        }
      if (k < 32) e = ((e * k) >> 5) & MASK;
      if (!e) continue;
      if (tint) e = satAdd(e, tint);
      *d = bswap(pack(e));
    }
  }
}

// ---------------------------------------------------------------- chế độ trưng bày
namespace {
// Điểm neo của nhân vật: trục giữa x = 120, mặt bệ y = SHOW_FEET; sprite CW x CH vẽ ở tỉ lệ SHOW_SCALE, đặt bằng mép dưới.
AuraPose showPose(float t, float lift) {
  float st = sinf(t * STEP_HZ * 3.14159f);
  float bounce = cfg::BOUNCE ? 1.6f * fabsf(st) : 0.0f, hover = 2.0f * sinf(t * 0.9f);
  return AuraPose{120.0f, SHOW_FEET + 2.0f, 120.0f, SHOW_FEET - lift - bounce - hover, SHOW_SCALE};
}
struct GlowJob { const Aura* a; uint16_t* fb; const AuraPose* p; float t, vis; };
void backThunk(void* ctx, int part) { GlowJob* j = (GlowJob*)ctx; j->a->drawBack(j->fb, *j->p, j->t, j->vis, part); }
void glowThunk(void* ctx, int part) { GlowJob* j = (GlowJob*)ctx; j->a->glowRows(j->fb, *j->p, j->t, j->vis, part); }
} // namespace

void Chibi::updateShow(float dt) {
  bool done = anim_.update(dt);
  State s = anim_.state();
  if (s != ENTER && s != EXIT && s != IDLE) { start(IDLE); s = IDLE; }
  if (done && s == EXIT) {
    sign_ = (sign_ + 1) % N_SIGN; stay_ = 0; pend_ = -1; fx_.reset(); clipT_ = 0;
    start(ENTER);
  } else if (done && s == ENTER) start(IDLE);
  else if (s == IDLE && (pend_ >= 0 || (stay_ > SHOW_STAY_S && sinceInput_ > SHOW_STAY_S))) { pend_ = -1; start(ACT_NEXT); }

  // chớp mắt: 2,5 - 5,5 giây một lần, thỉnh thoảng chớp đôi
  if (blinkLeft_ > 0 || (blinkT_ -= dt) <= 0) {
    if (blinkLeft_ == 0) { blinkLeft_ = fx_.rnd() < 0.25f ? 2 : 1; blink_ = 0; }
    blink_ += dt / 0.17f;
    if (blink_ >= 1.0f) { blink_ = 0; if (--blinkLeft_ == 0) blinkT_ = fx_.rs(2.5f, 5.5f); }
  }

  if (cfg::PARTICLES && anim_.state() != EXIT) fx_.ambient(sign_, 120.0f, SHOW_FEET, 1.0f, dt);
  if (cfg::SIGN_FX && sign_ == 8 && anim_.state() == IDLE) {    // Nhân Mã: mũi tên sáng bay chéo và sao
    if ((arrowT_ -= dt) <= 0) {
      arrowT_ = fx_.rs(0.7f, 1.6f);
      float y0 = fx_.rs(70, 200);
      fx_.emit(Fx::STREAK, 8, y0, fx_.rs(190, 250), -fx_.rs(50, 90), 1.1f, C_ARROW, 7, 0, fx_.rnd() < 0.3f);
      fx_.emit(Fx::STREAK, 8, y0 + 1, 220, -70, 1.1f, C_STAR, 3, 0, false);
    }
    if (fx_.rnd() < dt * 3.0f) fx_.emit(Fx::PLUS, fx_.rs(14, 226), fx_.rs(40, 200), 0, -4, fx_.rs(0.5f, 0.9f), C_STAR, 2 + (int)fx_.rs(0, 1.99f), 0, false);
  }
  fx_.update(dt);
  clipT_ += dt;
  if (auraSign_ != sign_) { aura_.setBody(!clip_[sign_].valid()); aura_.prepare(sign_, chr(sign_), CW, CH, title(sign_), TW, TH); auraSign_ = sign_; }
  aura_.update(dt, showPose(t_, anim_.pose(t_, 1.0f).oy));
}

void Chibi::drawShow() {
  Canvas cv{fb_};
  const uint8_t* c = COL[sign_];
  State s = anim_.state();
  float u = anim_.u();
  Pose p = anim_.pose(t_, 1.0f);
  float vis = s == ENTER ? smooth(u) : s == EXIT ? 1.0f - smooth(u) : 1.0f;

  // quầng sau lưng phải vẽ trước tiên (ghi thẳng lên nền đen), rồi mới tới tên cung
  AuraPose ap = showPose(t_, p.oy);
  float ph = t_ * STEP_HZ * 3.14159f, st = sinf(ph);
  float ax = ap.ax, ay = ap.ay;
  if (auraSign_ == sign_) {
    GlowJob gj{&aura_, fb_, &ap, t_, vis};
    if (par_) { aura_.drawBack(fb_, ap, t_, vis, 2); par_(backThunk, &gj); par_(glowThunk, &gj); }
    else { aura_.drawBack(fb_, ap, t_, vis); aura_.glowRows(fb_, ap, t_, vis, -1); }
  }
  blit(title(sign_), TW, TH, (W - TW) / 2, 3, (int)(vis * 32.0f + 0.5f));
  fx_.draw(cv, false);
  if (cfg::SIGN_FX && sign_ == 11) fx_.skillDraw(cv, 11, ax, SHOW_FEET, 1.0f, t_, 0.0f);     // Song Ngư: hai cá linh hồn

  const Clip& cl = clip_[sign_];
  if (cl.valid()) {                                             // nhân vật có đoạn hoạt hình: phát khung của video, không biến dạng gì thêm
    cl.draw(fb_, (int)(clipT_ * cl.fps()) % cl.frames(), (W - cl.w()) / 2, (int)SHOW_FEET + 5 - cl.h(), (int)(vis * 32.0f + 0.5f));
    fx_.draw(cv, true);
    if (auraSign_ == sign_) aura_.drawFront(fb_, ap, t_, vis);
    return;
  }

  Warp wp;
  const Rig& rig = RIG[sign_];
  if (rig.valid && s == IDLE) {
    wp.rig = &rig;
    if (cfg::LEGS) { wp.liftL = 4.5f * (st > 0 ? st : 0); wp.liftR = 4.5f * (st < 0 ? -st : 0); }
    if (cfg::HEAD) { wp.headDx = 1.5f * sinf(t_ * 1.15f) + 0.5f * sinf(ph); wp.headDy = 0.8f * sinf(ph * 2.0f + 0.6f); }
    if (cfg::SWAY) { wp.swayA = 0.9f; wp.swayPh = t_ * 2.6f; }
    if (cfg::BLINK && blinkLeft_ > 0) wp.blink = blink_ < 0.5f ? blink_ * 2.0f : 2.0f - blink_ * 2.0f;
    wp.lid = expand(chr(sign_)[rig.skinV * CW + rig.skinU]);
    wp.lash = ex8(C_LASH, 1.0f);
  }
  const uint8_t* tc = (s == ENTER || s == EXIT) ? C_WHITE : c;
  sprite(chr(sign_), CW, CH, ax, ay, SHOW_SCALE * p.sx, SHOW_SCALE * p.sy, p.sh, false, (int)(clamp01(p.br) * 32.0f + 0.5f),
         p.tint > 0.01f ? ex8(tc, p.tint * 0.8f) : 0, false, wp.rig ? &wp : nullptr);

  fx_.draw(cv, true);
  if (auraSign_ == sign_) aura_.drawFront(fb_, ap, t_, vis);
}

void Chibi::hud() {
  const uint8_t* c = COL[sign_];
  State s = anim_.state();
  // chân dung biểu cảm trong khung neon vát góc
  float m = exprT_ >= EXPR_FADE ? 1.0f : exprT_ / EXPR_FADE;
  blitMix(face(sign_, prevExpr_), face(sign_, expr_), FW, FH, FACE_X, FACE_Y, (int)(m * 32.0f + 0.5f), 32);
  float pulse = 0.78f + 0.12f * sinf(t_ * 2.4f) + (m < 1 ? 0.9f * (1.0f - m) : 0.0f);
  uint16_t cf = shade(c, pulse), cd = shade(c, 0.36f);
  const int x0 = FACE_X - 3, y0 = FACE_Y - 3, x1 = FACE_X + FW + 2, y1 = FACE_Y + FH + 2, q = 10;
  for (int i = 0; i < 2; ++i) {
    int a = x0 + i, b = y0 + i, e = x1 - i, f = y1 - i;
    if (a < 0 || b < 0) continue;
    g_.hline(a + q, b, e - a - 2 * q + 1, cf); g_.hline(a + q, f, e - a - 2 * q + 1, cf);
    g_.vline(a, b + q, f - b - 2 * q + 1, cf); g_.vline(e, b + q, f - b - 2 * q + 1, cf);
    g_.line(a, b + q, a + q, b, cf); g_.line(e - q, b, e, b + q, cf);
    g_.line(a, f - q, a + q, f, cf); g_.line(e - q, f, e, f - q, cf);
  }
  if (m < 1) g_.hline(FACE_X + 2, FACE_Y + (int)(m * (FH - 1)), FW - 4, shade(c, 1.6f));

  // tên cung, tên trạng thái (hoặc tên chiêu), số thứ tự
  blit(title(sign_), TW, TH, TITLE_X, TITLE_Y, 32);
  float st = clamp01(anim_.time() / 0.18f);
  const char* name = s == SKILL ? SKILL_NAME[sign_] : STATE_INFO[s].name;
  g_.text(name, HUD_CX, 38 + (int)(4.0f * (1.0f - st)), shade(c, 0.4f + 0.75f * st), Gfx::TC, 2);
  g_.hline(HUD_CX - 50, 58, 100, cd);
  char buf[32];
  snprintf(buf, sizeof(buf), "< %02d / %02d >", sign_ + 1, N_SIGN);
  g_.text(buf, HUD_CX, 64, cd, Gfx::TC);
  if (sinceInput_ > 12.0f && (s == IDLE || s == WALK)) g_.text("1x REACT 2x SKILL 3x NEXT", 120, 231, shade(c, 0.30f), Gfx::TC);
}

void Chibi::draw(int rs) {
  if (rs == 0) return;
  fb_ = g_.buffer();
  memset(fb_, 0, W * H * sizeof(uint16_t));
  if (show_) { drawShow(); return; }
  Canvas cv{fb_};
  const uint8_t* c = COL[sign_];
  State s = anim_.state();
  float u = anim_.u();
  Pose p = anim_.pose(t_, dir_);

  hud();

  float sk = shake_ > 0 ? shake_ : 0;
  float shx = 3.0f * sk * sinf(t_ * 95.0f), shy = 2.0f * sk * sinf(t_ * 71.0f);
  float ax = x_ + p.ox + shx, ay = GROUND + 3.0f - p.oy + shy, gy = GROUND + shy;

  // mặt đất: vạch neon mờ dần hai đầu, vệt sáng dưới chân co lại khi nhân vật nhảy lên
  for (int xx = 6; xx < W - 6; ++xx) {
    float e = xx < 40 ? (xx - 6) / 34.0f : xx > W - 41 ? (W - 7 - xx) / 34.0f : 1.0f;
    cv.add(xx, (int)gy + 2, ex8(c, 0.30f * e));
  }
  float gw = 40.0f * p.sx * (1.0f - clamp01(p.oy / 80.0f));
  for (int k = 0; k < 3; ++k) cv.ring(x_ + shx, gy + 2, gw - k * 6, 3.5f - k, ex8(c, 0.25f + 0.12f * k), 60);

  // vòng phép dưới chân khi tung chiêu
  float cst = s == SKILL ? smooth(u / 0.15f) * (1.0f - smooth((u - 0.82f) / 0.18f)) : 0.0f;
  if (cst > 0.01f) {
    float R = 66.0f * cst;
    cv.ring(x_, gy + 1, R, R * 0.22f, ex8(c, cst), 110);
    cv.ring(x_, gy + 1, R * 0.80f, R * 0.176f, ex8(C_WHITE, 0.5f * cst), 80);
    for (int i = 0; i < 6; ++i) {
      float a = t_ * 2.2f + i * 1.0472f, b = a + 2.0944f;
      cv.line(x_ + R * 0.8f * cosf(a), gy + 1 + R * 0.176f * sinf(a), x_ + R * 0.8f * cosf(b), gy + 1 + R * 0.176f * sinf(b), ex8(c, 0.55f * cst));
    }
    for (int i = 0; i < 12; ++i) {
      float a = -t_ * 1.4f + i * 0.5236f;
      cv.add((int)(x_ + R * 0.9f * cosf(a)), (int)(gy + 1 + R * 0.2f * sinf(a)), ex8(C_WHITE, cst));
    }
  }
  // cột sáng lúc xuất hiện / biến mất
  if (s == ENTER || s == EXIT) {
    float k = s == ENTER ? 1.0f - smooth(u) : smooth(u);
    int hw = (int)(3 + 22 * (s == ENTER ? 1.0f - u : u));
    for (int xx = -hw; xx <= hw; ++xx) {
      uint32_t e = ex8(c, 0.55f * k * (1.0f - fabsf((float)xx) / (hw + 1)));
      for (int yy = 0; yy < (int)gy; yy += 1) cv.add((int)x_ + xx, yy, e);
    }
    cv.ring(x_, gy + 1, 60.0f * (s == ENTER ? u : 1.0f - u), 12.0f * (s == ENTER ? u : 1.0f - u), ex8(C_WHITE, k), 90);
  }

  fx_.draw(cv, false);
  fx_.skillDraw(cv, sign_, x_, gy, dir_, t_, cst);

  // nhân vật (ảnh gốc nhìn sang phải khi dir = +1)
  const uint8_t* tc = s == ANGRY ? C_RED : (s == ENTER || s == EXIT || s == SURPRISED || s == ATTACK) ? C_WHITE : c;
  uint32_t tint = p.tint > 0.01f ? ex8(tc, p.tint * 0.8f) : 0;
  int k = (int)(clamp01(p.br) * 32.0f + 0.5f);
  bool flip = dir_ < 0;
  float sx = SCALE * p.sx, sy = SCALE * p.sy;
  if (s == RUN) sprite(chr(sign_), CW, CH, ax - dir_ * 16, ay, sx, sy, p.sh, flip, 7, 0, true);            // vệt bóng khi chạy
  if (sign_ == 2 && cst > 0.01f) {                                                                          // Song Tử: hai phân thân
    float off = 46.0f * cst + 6.0f * sinf(t_ * 6.0f);
    sprite(chr(sign_), CW, CH, ax - off, ay, sx, sy, p.sh, flip, (int)(15 * cst), ex8(c, 0.10f), true);
    sprite(chr(sign_), CW, CH, ax + off, ay, sx, sy, p.sh, !flip, (int)(15 * cst), ex8(c, 0.10f), true);
  }
  sprite(chr(sign_), CW, CH, ax, ay, sx, sy, p.sh, flip, k, tint, false);

  fx_.draw(cv, true);

  // vệt chém khi tấn công
  if (s == ATTACK && u > 0.30f && u < 0.62f) {
    float kk = 1.0f - fabsf(u - 0.44f) / 0.18f, cxs = x_ + dir_ * 34, cys = GROUND - 66;
    for (int r = 0; r < 4; ++r)
      cv.ring(cxs, cys, dir_ * (34.0f + r), 46.0f + r, ex8(r < 2 ? C_WHITE : c, kk), 60, -1.2f + (u - 0.30f) * 3.0f, 0.2f + (u - 0.30f) * 4.5f);
  }
  // ký hiệu cảm xúc trên đầu
  int hx = (int)(x_ + dir_ * 30), hy = (int)(GROUND - HEAD - p.oy);
  if (s == SURPRISED && u < 0.8f) g_.text("!", hx, hy - 8 - (int)(6 * clamp01(u / 0.15f)), shade(C_WHITE, 1), Gfx::TC, 3);
  if (s == ANGRY && ((int)(t_ * 8) & 1)) g_.text("!!", hx, hy - 4, shade(C_RED, 1), Gfx::TC, 2);
  if (s == SLEEP)
    for (int i = 0; i < 3; ++i) {
      float f = anim_.time() * 0.55f + i * 0.33f; f -= floorf(f);
      g_.text(i == 1 ? "Z" : "z", hx + (int)(f * 22) + (int)(4 * sinf(f * 9)), hy + 14 - (int)(f * 40), shade(c, 1.0f - f), Gfx::TC, 1 + (f > 0.5f));
    }
}

} // namespace chibi
